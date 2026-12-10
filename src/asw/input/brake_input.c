/**
 * @file brake_input.c
 * @brief 制动事件候选确认、失效和时间回绕处理。
 */

#include "brake_input.h"

#include <stddef.h>

bool BrakeInput_Init(BrakeInput_State *state, const BrakeInput_Config *config)
{
    if (state == NULL)
    {
        return false;
    }

    *state = (BrakeInput_State){0};

    if ((config == NULL) || (config->debounce_ms == 0U) || (config->debounce_ms > 1000U) ||
        (config->max_age_ms == 0U) || (config->max_age_ms > 1000U))
    {
        return false;
    }

    state->config = *config;
    state->configured = true;
    return true;
}

void BrakeInput_Update(BrakeInput_State *state, bool active, bool electrical_valid, uint32_t sample_ms)
{
    if ((state == NULL) || !state->configured)
    {
        return;
    }

    if (!electrical_valid)
    {
        state->quality = BRAKE_INPUT_FAULT;
        state->seen = false;
        return;
    }

    const uint32_t gap = sample_ms - state->last_ms;

    if (state->seen && (gap == 0U))
    {
        /* 同一时间戳相互矛盾时拒绝，不让旧样本延长有效期。 */
        if (active != state->candidate)
        {
            state->quality = BRAKE_INPUT_FAULT;
            state->seen = false;
        }

        return;
    }

    if (!state->seen || (gap >= state->config.max_age_ms) || (active != state->candidate))
    {
        state->candidate = active;
        state->candidate_ms = sample_ms;
        state->quality = BRAKE_INPUT_WAITING;
    }
    else if ((sample_ms - state->candidate_ms) >= state->config.debounce_ms)
    {
        state->quality = BRAKE_INPUT_VALID;
    }

    state->last_ms = sample_ms;
    state->seen = true;
}

BrakeInput_Event BrakeInput_Get(const BrakeInput_State *state, uint32_t now_ms)
{
    BrakeInput_Event event = {BRAKE_INPUT_FAULT, false, 0U};

    if ((state == NULL) || !state->configured)
    {
        return event;
    }

    event.quality = state->quality;
    event.sample_ms = state->last_ms;

    if (state->seen && ((now_ms - state->last_ms) >= state->config.max_age_ms))
    {
        event.quality = BRAKE_INPUT_STALE;
    }

    event.active = (event.quality == BRAKE_INPUT_VALID) && state->candidate;
    return event;
}
