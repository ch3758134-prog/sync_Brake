/**
 * @file event_relative.c
 * @brief 制动前滑动基线与事件内冻结；相对比力不等同车辆减速度。
 */

#include "event_relative.h"

#include <stddef.h>

#define SAMPLE_AGE_MS (30U)
#define MIN_WINDOW_MS (150U)
#define MAX_SPAN_MG   (40)
#define MAX_EVENT_MS  (3000U)

void EventRelative_Init(EventRelative_State *state)
{
    if (state != NULL)
    {
        *state = (EventRelative_State){0};
    }
}

static void Reject(EventRelative_State *state)
{
    EventRelative_Init(state);
    state->phase = EVENT_RELATIVE_REJECTED;
}

static void Collect(EventRelative_State *state, const Motion_Observation *motion, bool stable)
{
    if (!stable)
    {
        EventRelative_Init(state);
        return;
    }

    if (state->count != 0U)
    {
        const uint32_t gap = motion->sample_ms - state->last_sample_ms;

        if (gap == 0U)
        {
            return;
        }

        if (gap >= SAMPLE_AGE_MS)
        {
            EventRelative_Init(state);
        }
    }

    state->values[state->next] = motion->force_mg;
    state->stamps[state->next] = motion->sample_ms;
    state->next = (uint8_t)((state->next + 1U) % EVENT_RELATIVE_WINDOW);
    state->last_sample_ms = motion->sample_ms;

    if (state->count < EVENT_RELATIVE_WINDOW)
    {
        ++state->count;
    }

    state->phase = EVENT_RELATIVE_WAITING;

    if ((state->count != EVENT_RELATIVE_WINDOW) ||
        ((motion->sample_ms - state->stamps[state->next]) < MIN_WINDOW_MS))
    {
        return;
    }

    int32_t low = state->values[0];
    int32_t high = low;
    int32_t sum = 0;

    for (uint8_t i = 0U; i < EVENT_RELATIVE_WINDOW; ++i)
    {
        const int32_t value = state->values[i];
        low = (value < low) ? value : low;
        high = (value > high) ? value : high;
        sum += value;
    }

    if ((high - low) <= MAX_SPAN_MG)
    {
        state->baseline_mg = sum / (int32_t)EVENT_RELATIVE_WINDOW;
        state->phase = EVENT_RELATIVE_BASELINE;
    }
}

void EventRelative_Update(EventRelative_State *state, const Motion_Observation *motion, bool stable,
                          bool raw_active, bool raw_valid, const BrakeInput_Event *brake, uint32_t now_ms)
{
    if (state == NULL)
    {
        return;
    }

    state->relative_valid = false;

    if (!raw_valid || (brake == NULL) || ((now_ms - brake->sample_ms) >= SAMPLE_AGE_MS) ||
        (brake->quality == BRAKE_INPUT_STALE) || (brake->quality == BRAKE_INPUT_FAULT) ||
        (motion == NULL) || !motion->projection_valid || ((now_ms - motion->sample_ms) >= SAMPLE_AGE_MS) ||
        (motion->force_mg < -64000) || (motion->force_mg > 64000))
    {
        Reject(state);
        return;
    }

    if (!raw_active)
    {
        if ((brake->quality != BRAKE_INPUT_VALID) || brake->active)
        {
            Reject(state);
            return;
        }

        if ((state->phase == EVENT_RELATIVE_FROZEN) || (state->phase == EVENT_RELATIVE_REJECTED))
        {
            EventRelative_Init(state);
        }

        Collect(state, motion, stable);
        return;
    }

    if (state->phase == EVENT_RELATIVE_BASELINE)
    {
        if ((now_ms - state->last_sample_ms) >= SAMPLE_AGE_MS)
        {
            Reject(state);
            return;
        }

        state->event_ms = now_ms;
        state->phase = EVENT_RELATIVE_FROZEN;
    }

    if ((state->phase != EVENT_RELATIVE_FROZEN) || ((now_ms - state->event_ms) >= MAX_EVENT_MS) ||
        ((motion->sample_ms - state->last_sample_ms) >= SAMPLE_AGE_MS))
    {
        Reject(state);
        return;
    }

    state->last_sample_ms = motion->sample_ms;

    if ((brake->quality == BRAKE_INPUT_VALID) && brake->active)
    {
        state->relative_mg = state->baseline_mg - motion->force_mg;
        state->relative_valid = true;
    }
    else if (brake->quality != BRAKE_INPUT_WAITING)
    {
        Reject(state);
    }
}
