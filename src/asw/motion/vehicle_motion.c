/**
 * @file vehicle_motion.c
 * @brief 有符号轴投影与独立参考减法，明确未验证运动量的边界。
 */

#include "vehicle_motion.h"

#include <stddef.h>

VehicleMotion_State VehicleMotion_Evaluate(const Acceleration_State *acceleration,
                                           const VehicleMotion_Mount *mount,
                                           const VehicleMotion_Reference *reference,
                                           uint32_t now_ms, uint32_t max_age_ms)
{
    VehicleMotion_State result = {0};

    if ((acceleration == NULL) || (mount == NULL) || !mount->confirmed ||
        (mount->forward_axis >= 3U) || ((mount->forward_sign != 1) && (mount->forward_sign != -1)) ||
        (mount->bias_mg < -16000) || (mount->bias_mg > 16000) ||
        (max_age_ms == 0U) || (max_age_ms > 1000U) ||
        (acceleration->quality != ACCELERATION_VALID) ||
        ((now_ms - acceleration->read_ms) >= max_age_ms))
    {
        return result;
    }

    const int32_t axis = acceleration->filtered_mg[mount->forward_axis];

    if ((axis < -16000) || (axis > 16000))
    {
        return result;
    }

    result.specific_force_mg = axis * mount->forward_sign - mount->bias_mg;
    result.sample_ms = acceleration->read_ms;
    result.projection_valid = true;

    if ((reference != NULL) && reference->valid && reference->forward_confirmed &&
        (reference->projected_gravity_mg >= -1000) && (reference->projected_gravity_mg <= 1000) &&
        ((now_ms - reference->sample_ms) < max_age_ms))
    {
        result.deceleration_mg = reference->projected_gravity_mg - result.specific_force_mg;
        result.trusted = true;
    }

    return result;
}
