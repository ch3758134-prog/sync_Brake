/**
 * @file motion_observer.c
 * @brief 定点三维投影和显式误差传播，避免将倾斜或静态信号当作车辆速度。
 */

#include "motion_observer.h"

#include <stddef.h>

static bool MountValid(const Motion_Mount *mount)
{
    if ((mount == NULL) || !mount->confirmed)
    {
        return false;
    }

    int32_t norm = 0;

    for (uint8_t axis = 0U; axis < 3U; ++axis)
    {
        const int32_t v = mount->forward_q14[axis];

        if ((v < -MOTION_VECTOR_ONE) || (v > MOTION_VECTOR_ONE) ||
            (mount->bias_mg[axis] < -16000) || (mount->bias_mg[axis] > 16000))
        {
            return false;
        }

        norm += v * v;
    }

    /* Q14 单位向量长度容差约1%，不是安装角误差证明。 */
    return (norm >= 263093862) && (norm <= 273830707);
}

Motion_Observation MotionObserver_Evaluate(const Acceleration_State *sample, const Motion_Mount *mount,
                                           const Motion_Reference *reference, uint32_t now_ms,
                                           uint32_t max_age_ms, uint16_t sensor_uncertainty_mg)
{
    Motion_Observation result = {0};

    if (!MountValid(mount) || (sample == NULL) || (sample->quality != ACCELERATION_VALID) ||
        (max_age_ms == 0U) || (max_age_ms > 1000U) || ((now_ms - sample->read_ms) >= max_age_ms))
    {
        return result;
    }

    int32_t dot = 0;

    for (uint8_t axis = 0U; axis < 3U; ++axis)
    {
        const int32_t value = sample->filtered_mg[axis];

        if ((value < -16000) || (value > 16000))
        {
            return result;
        }

        /* 3 * 32000 * 16384 小于 INT32_MAX。 */
        dot += (value - mount->bias_mg[axis]) * mount->forward_q14[axis];
    }

    result.force_mg = (dot >= 0) ? (dot + MOTION_VECTOR_ONE / 2) / MOTION_VECTOR_ONE :
                                   (dot - MOTION_VECTOR_ONE / 2) / MOTION_VECTOR_ONE;
    result.sample_ms = sample->read_ms;
    result.projection_valid = true;

    if ((reference == NULL) || !reference->valid || ((now_ms - reference->sample_ms) >= max_age_ms) ||
        (reference->gravity_mg < -1000) || (reference->gravity_mg > 1000) ||
        (reference->uncertainty_mg == 0U) || (reference->uncertainty_mg > 1000U) ||
        (sensor_uncertainty_mg == 0U) || (sensor_uncertainty_mg > 1000U))
    {
        return result;
    }

    if ((reference->direction != MOTION_DIRECTION_FORWARD) &&
        (reference->direction != MOTION_DIRECTION_REVERSE) && (reference->direction != MOTION_DIRECTION_STOPPED))
    {
        return result;
    }

    result.direction = reference->direction;
    result.reference_ms = reference->sample_ms;

    if (result.direction == MOTION_DIRECTION_STOPPED)
    {
        return result;
    }

    const int32_t forward_decel = reference->gravity_mg - result.force_mg;
    const int32_t error = (int32_t)reference->uncertainty_mg + sensor_uncertainty_mg + 1;
    result.deceleration_mg = (result.direction == MOTION_DIRECTION_FORWARD) ? forward_decel : -forward_decel;
    result.lower_mg = result.deceleration_mg - error;
    result.upper_mg = result.deceleration_mg + error;
    result.estimate_valid = true;
    return result;
}
