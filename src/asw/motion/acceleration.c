/**
 * @file acceleration.c
 * @brief 毫克单位信号质量、一阶滤波及稳定候选判断。
 */

#include "acceleration.h"

#include <stddef.h>

#define MAX_ABS_MG          (16000)
#define FILTER_Q            (256)
#define FILTER_TAU_MS       (40U)
#define MAX_FILTER_GAP_MS   (30U)
#define STALE_MS            (100U)
#define STABLE_HOLD_MS      (500U)
#define STABLE_DELTA_MG     (50)
#define GRAVITY_LOW_MG      (850)
#define GRAVITY_HIGH_MG     (1150)

static Acceleration_State state;
static int32_t filter_q[3];
static int32_t anchor_mg[3];
static uint32_t stable_since_ms;
static bool anchor_valid;

void Acceleration_Init(void)
{
    state = (Acceleration_State){0};
    anchor_valid = false;
}

void Acceleration_Invalidate(Acceleration_Quality reason)
{
    state = (Acceleration_State){0};
    state.quality = ((reason == ACCELERATION_STALE) || (reason == ACCELERATION_LIMIT)) ?
                    reason : ACCELERATION_FAULT;
    anchor_valid = false;
}

static bool NearGravity(const int32_t xyz_mg[3])
{
    /* 三轴最大平方和 768000000，int32_t 范围内；避免 MCU 浮点开销。 */
    const int32_t squared = xyz_mg[0] * xyz_mg[0] + xyz_mg[1] * xyz_mg[1] + xyz_mg[2] * xyz_mg[2];
    return (squared >= GRAVITY_LOW_MG * GRAVITY_LOW_MG) &&
           (squared <= GRAVITY_HIGH_MG * GRAVITY_HIGH_MG);
}

static void UpdateStability(const int32_t xyz_mg[3], uint32_t read_ms)
{
    if (!NearGravity(xyz_mg))
    {
        anchor_valid = false;
        state.stable = false;
        return;
    }

    bool within = anchor_valid;

    for (uint8_t axis = 0U; axis < 3U; ++axis)
    {
        const int32_t difference = xyz_mg[axis] - anchor_mg[axis];

        if ((difference > STABLE_DELTA_MG) || (difference < -STABLE_DELTA_MG))
        {
            within = false;
        }
    }

    if (!within)
    {
        for (uint8_t axis = 0U; axis < 3U; ++axis)
        {
            anchor_mg[axis] = xyz_mg[axis];
        }

        stable_since_ms = read_ms;
        anchor_valid = true;
    }

    state.stable = (read_ms - stable_since_ms) >= STABLE_HOLD_MS;
}

void Acceleration_Update(const int32_t xyz_mg[3], uint32_t read_ms, bool at_limit)
{
    if (xyz_mg == NULL)
    {
        Acceleration_Invalidate(ACCELERATION_FAULT);
        return;
    }

    for (uint8_t axis = 0U; axis < 3U; ++axis)
    {
        if ((xyz_mg[axis] > MAX_ABS_MG) || (xyz_mg[axis] < -MAX_ABS_MG))
        {
            Acceleration_Invalidate(ACCELERATION_FAULT);
            return;
        }
    }

    if (at_limit)
    {
        Acceleration_Invalidate(ACCELERATION_LIMIT);
        return;
    }

    const uint32_t dt_ms = read_ms - state.read_ms;
    const bool reset = (state.quality != ACCELERATION_VALID) || (dt_ms > MAX_FILTER_GAP_MS);

    if (!reset && (dt_ms == 0U))
    {
        return;
    }

    if (reset)
    {
        anchor_valid = false;
    }

    for (uint8_t axis = 0U; axis < 3U; ++axis)
    {
        const int32_t target = xyz_mg[axis] * FILTER_Q;

        if (reset)
        {
            filter_q[axis] = target;
        }
        else
        {
            /* dt <= 30ms，Q8 差值乘时间不会溢出 int32_t。 */
            filter_q[axis] += (target - filter_q[axis]) * (int32_t)dt_ms /
                              (int32_t)(FILTER_TAU_MS + dt_ms);
        }

        state.raw_mg[axis] = xyz_mg[axis];
        state.filtered_mg[axis] = filter_q[axis] / FILTER_Q;
    }

    state.read_ms = read_ms;
    state.quality = ACCELERATION_VALID;
    UpdateStability(xyz_mg, read_ms);
}

Acceleration_State Acceleration_Get(uint32_t now_ms)
{
    if ((state.quality == ACCELERATION_VALID) && ((now_ms - state.read_ms) >= STALE_MS))
    {
        Acceleration_Invalidate(ACCELERATION_STALE);
    }

    return state;
}
