/**
 * @file brake_request.c
 * @brief 外部曲线匹配、单调插值和有界请求变化；仅软件验证。
 */

#include "brake_request.h"

#include <stddef.h>

bool BrakeRequest_CurveValid(const BrakeCurve *curve)
{
    if ((curve == NULL) || (curve->profile_id == 0U) || (curve->parameter.weight_id == 0U) ||
        (curve->parameter.level < 1U) || (curve->parameter.level > 10U) ||
        (curve->points == NULL) || (curve->count < 2U) || (curve->count > BRAKE_CURVE_MAX_POINTS) ||
        (curve->rise_per_ms == 0U) || (curve->rise_per_ms > BRAKE_REQUEST_MAX) ||
        (curve->fall_per_ms == 0U) || (curve->fall_per_ms > BRAKE_REQUEST_MAX) ||
        (curve->max_step_ms == 0U) || (curve->max_step_ms > 1000U) ||
        (curve->points[0].deceleration_mg != 0U) || (curve->points[0].request > BRAKE_REQUEST_MAX))
    {
        return false;
    }

    for (uint8_t index = 1U; index < curve->count; ++index)
    {
        const BrakeCurve_Point a = curve->points[index - 1U];
        const BrakeCurve_Point b = curve->points[index];

        if ((b.deceleration_mg <= a.deceleration_mg) || (b.deceleration_mg > 16000U) ||
            (b.request < a.request) || (b.request > BRAKE_REQUEST_MAX))
        {
            return false;
        }
    }

    return true;
}

static uint16_t Interpolate(const BrakeCurve *curve, int32_t deceleration_mg)
{
    if (deceleration_mg <= 0)
    {
        return curve->points[0].request;
    }

    for (uint8_t index = 1U; index < curve->count; ++index)
    {
        const BrakeCurve_Point a = curve->points[index - 1U];
        const BrakeCurve_Point b = curve->points[index];

        if (deceleration_mg <= b.deceleration_mg)
        {
            const uint32_t span = (uint32_t)b.deceleration_mg - a.deceleration_mg;
            const uint32_t offset = (uint32_t)deceleration_mg - a.deceleration_mg;
            const uint32_t rise = (uint32_t)b.request - a.request;
            return (uint16_t)(a.request + (offset * rise) / span);
        }
    }

    return curve->points[curve->count - 1U].request;
}

BrakeRequest_State BrakeRequest_Step(BrakeRequest_State previous, const BrakeParameter_Profile *profile,
                                     const BrakeParameter_Value *parameter, const System_Status *system,
                                     const VehicleMotion_State *motion, const BrakeCurve *curve,
                                     uint32_t dt_ms)
{
    BrakeRequest_State result = {0};

    if (!BrakeParameter_IsValid(profile, parameter) || !BrakeRequest_CurveValid(curve) ||
        (system == NULL) || (motion == NULL) || (system->availability != SYSTEM_CANDIDATE_READY) ||
        ((system->faults & ~(uint32_t)SYSTEM_FAULT_DISPLAY) != 0U) || !system->brake_event ||
        !motion->projection_valid || !motion->trusted ||
        (motion->deceleration_mg < -16000) || (motion->deceleration_mg > 16000) ||
        (curve->profile_id != profile->profile_id) || (curve->parameter.weight_id != parameter->weight_id) ||
        (curve->parameter.level != parameter->level) || (dt_ms == 0U) || (dt_ms > curve->max_step_ms) ||
        (previous.request > BRAKE_REQUEST_MAX))
    {
        return result;
    }

    const uint32_t current = previous.active ? previous.request : 0U;
    const uint32_t target = Interpolate(curve, motion->deceleration_mg);

    if (target >= current)
    {
        const uint32_t limit = current + (uint32_t)curve->rise_per_ms * dt_ms;
        result.request = (uint16_t)((target < limit) ? target : limit);
    }
    else
    {
        const uint32_t step = (uint32_t)curve->fall_per_ms * dt_ms;
        result.request = (uint16_t)(((current - target) > step) ? current - step : target);
    }

    result.active = true;
    return result;
}
