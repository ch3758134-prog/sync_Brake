/**
 * @file parameter_autosave.c
 * @brief 合并自动提交、有限重试及失败回读确认。
 */

#include "parameter_autosave.h"

#include <stddef.h>

#define COALESCE_MS (500U)
#define RETRY_MS    (1000U)

void ParameterAutosave_Init(ParameterAutosave_State *state)
{
    if (state != NULL)
    {
        *state = (ParameterAutosave_State){0};
    }
}

bool ParameterAutosave_Queue(ParameterAutosave_State *state, const ParameterStore_Value *value,
                             uint32_t now_ms, bool immediate)
{
    if ((state == NULL) || (value == NULL) || state->fault || (value->profile_id == 0U) ||
        (value->weight_id == 0U) || (value->level < 1U) || (value->level > 10U))
    {
        return false;
    }

    state->value = *value;
    state->since_ms = now_ms;
    state->delay_ms = state->retried ? RETRY_MS : (immediate ? 0U : COALESCE_MS);
    state->pending = true;
    return true;
}

static ParameterAutosave_Result Saved(ParameterAutosave_State *state)
{
    state->pending = false;
    state->retried = false;
    return PARAMETER_AUTOSAVE_SAVED;
}

static ParameterAutosave_Result Fault(ParameterAutosave_State *state)
{
    state->pending = false;
    state->fault = true;
    return PARAMETER_AUTOSAVE_FAULT;
}

ParameterAutosave_Result ParameterAutosave_Run(ParameterAutosave_State *state,
                                               const ParameterStore_Backend *backend,
                                               uint32_t now_ms, bool maintenance_allowed)
{
    if (state == NULL)
    {
        return PARAMETER_AUTOSAVE_FAULT;
    }

    if (state->fault)
    {
        return PARAMETER_AUTOSAVE_FAULT;
    }

    if (!state->pending)
    {
        return PARAMETER_AUTOSAVE_IDLE;
    }

    if (!maintenance_allowed || ((now_ms - state->since_ms) < state->delay_ms))
    {
        return PARAMETER_AUTOSAVE_PENDING;
    }

    const ParameterStore_Result result = ParameterStore_Save(backend, state->value.profile_id, &state->value, true);

    if ((result == PARAMETER_STORE_OK) || (result == PARAMETER_STORE_RECOVERED))
    {
        return Saved(state);
    }

    if (result != PARAMETER_STORE_IO_ERROR)
    {
        return Fault(state);
    }

    /* 写操作返回错误不保证未提交；先检查最新完整记录，不盲目重复擦写。 */
    ParameterStore_Value observed;
    const ParameterStore_Result load = ParameterStore_Load(backend, state->value.profile_id, &observed);
    const bool readable = (load == PARAMETER_STORE_OK) || (load == PARAMETER_STORE_RECOVERED);

    if (readable && (observed.weight_id == state->value.weight_id) && (observed.level == state->value.level))
    {
        return Saved(state);
    }

    if (!state->retried && (readable || (load == PARAMETER_STORE_EMPTY)))
    {
        state->retried = true;
        state->since_ms = now_ms;
        state->delay_ms = RETRY_MS;
        return PARAMETER_AUTOSAVE_RETRY;
    }

    return Fault(state);
}
