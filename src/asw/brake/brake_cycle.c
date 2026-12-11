/**
 * @file brake_cycle.c
 * @brief 候选输入新鲜度、参数快照及周期失效管理。
 */

#include "brake_cycle.h"

#include <stddef.h>

#define MOTION_AGE_MS (30U)

bool BrakeCycle_Init(BrakeCycle_State *state)
{
    if (state == NULL)
    {
        return false;
    }

    *state = (BrakeCycle_State){0};
    const BrakeInput_Config timing = {10U, 25U};
    return BrakeInput_Init(&state->input, &timing);
}

static bool ConfigValid(const Proportional_Config *config)
{
    return (config != NULL) && (config->minimum <= config->maximum) &&
           (config->maximum <= 10000U) && (config->rise_per_step > 0U) &&
           (config->rise_per_step <= 10000U) && (config->fall_per_step > 0U) &&
           (config->fall_per_step <= 10000U) && (config->deadband_mg <= 2000U);
}

void BrakeCycle_Run(BrakeCycle_State *state, const BrakeCycle_Input *raw,
                    const Motion_Observation *motion, const Proportional_Config *config,
                    bool blocked, uint32_t now_ms)
{
    if (state == NULL)
    {
        return;
    }

    const uint32_t gap = now_ms - state->last_ms;
    const bool timing_ok = !state->started ||
                           ((gap >= BRAKE_CYCLE_PERIOD_MS) && (gap < BRAKE_CYCLE_MAX_GAP_MS));
    state->started = true;
    state->last_ms = now_ms;
    const bool input_ok = timing_ok && (raw != NULL) && raw->electrical_valid &&
                          ((now_ms - raw->sample_ms) < state->input.config.max_age_ms);
    const bool active = (raw != NULL) && raw->active;
    BrakeInput_Update(&state->input, active, input_ok, input_ok ? raw->sample_ms : now_ms);
    state->event = BrakeInput_Get(&state->input, now_ms);
    const bool motion_ok = (motion != NULL) && motion->projection_valid &&
                           ((now_ms - motion->sample_ms) < MOTION_AGE_MS) &&
                           (motion->force_mg >= -16000) && (motion->force_mg <= 16000);
    const bool valid = timing_ok && input_ok && motion_ok && !blocked && ConfigValid(config);

    if (!valid)
    {
        state->snapshot_valid = false;
    }
    else if ((state->event.quality == BRAKE_INPUT_VALID) && !active && !state->event.active)
    {
        /* 只在可信释放更新快照；活动中合法档级变化留待下一事件。 */
        state->snapshot = *config;
        state->snapshot_valid = true;
    }

    const int32_t effort = motion_ok ? -motion->force_mg : 0;
    Proportional_Step(&state->control, &state->snapshot, &state->event, active,
                      valid && state->snapshot_valid, effort);

    if (state->control.phase == 3U)
    {
        state->snapshot_valid = false;
    }
}
