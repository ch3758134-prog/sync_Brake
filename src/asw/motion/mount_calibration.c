/**
 * @file mount_calibration.c
 * @brief 静态纵向基线和相对变化的确定性定点实现。
 */

#include "mount_calibration.h"

#include <stddef.h>

#define MAX_AGE_MS (30U)
#define HOLD_MS (2000U)
#define MIN_SAMPLES (150U)
#define MAX_SAMPLES (2100U)
#define MAX_BASELINE_MG (300)
#define MAX_SPAN_MG (40)

bool MountCalibration_Start(MountCalibration_State *state, uint8_t axis, int8_t sign)
{
    if (state == NULL)
    {
        return false;
    }

    *state = (MountCalibration_State){0};

    if ((axis >= 3U) || ((sign != 1) && (sign != -1)))
    {
        state->status = MOUNT_REJECTED;
        return false;
    }

    state->axis = axis;
    state->sign = sign;
    state->status = MOUNT_COLLECTING;
    return true;
}

static bool ReadAxis(const MountCalibration_State *state, const Acceleration_State *sample,
                     uint32_t now_ms, int32_t *value)
{
    if ((sample == NULL) || (sample->quality != ACCELERATION_VALID) ||
        ((now_ms - sample->read_ms) >= MAX_AGE_MS) || (state->axis >= 3U) ||
        ((state->sign != 1) && (state->sign != -1)))
    {
        return false;
    }

    const int32_t axis = sample->filtered_mg[state->axis];

    if ((axis < -16000) || (axis > 16000))
    {
        return false;
    }

    *value = axis * state->sign;
    return true;
}

void MountCalibration_Update(MountCalibration_State *state, const Acceleration_State *sample, uint32_t now_ms)
{
    if ((state == NULL) || (state->status != MOUNT_COLLECTING))
    {
        return;
    }

    int32_t value;

    if (!ReadAxis(state, sample, now_ms, &value) || !sample->stable ||
        (value < -MAX_BASELINE_MG) || (value > MAX_BASELINE_MG))
    {
        state->status = MOUNT_REJECTED;
        return;
    }

    if (state->count == 0U)
    {
        state->start_ms = sample->read_ms;
        state->minimum = value;
        state->maximum = value;
    }
    else
    {
        const uint32_t gap = sample->read_ms - state->last_ms;

        if (gap == 0U)
        {
            return;
        }

        if ((gap > MAX_AGE_MS) || (state->count >= MAX_SAMPLES))
        {
            state->status = MOUNT_REJECTED;
            return;
        }
    }

    state->last_ms = sample->read_ms;
    state->sum += value;
    ++state->count;
    state->minimum = (value < state->minimum) ? value : state->minimum;
    state->maximum = (value > state->maximum) ? value : state->maximum;

    if ((state->maximum - state->minimum) > MAX_SPAN_MG)
    {
        state->status = MOUNT_REJECTED;
    }
    else if ((sample->read_ms - state->start_ms) >= HOLD_MS)
    {
        if (state->count < MIN_SAMPLES)
        {
            state->status = MOUNT_REJECTED;
        }
        else
        {
            state->baseline_mg = state->sum / (int32_t)state->count;
            state->status = MOUNT_BASELINE;
        }
    }
}

bool MountCalibration_Relative(const MountCalibration_State *state, const Acceleration_State *sample,
                               uint32_t now_ms, int32_t *relative_mg)
{
    int32_t value;

    if ((state == NULL) || (relative_mg == NULL) || (state->status != MOUNT_BASELINE) ||
        !ReadAxis(state, sample, now_ms, &value))
    {
        return false;
    }

    *relative_mg = state->baseline_mg - value;
    return true;
}
