/**
 * @file brake_curve_bench.c
 * @brief 可重复的合成曲线族；严禁用于物理执行。
 */

#include "brake_curve_bench.h"

#include <stddef.h>

bool BrakeCurveBench_Build(const BrakeParameter_Profile *profile, const BrakeParameter_Value *parameter,
                           BrakeCurve_Point points[BENCH_CURVE_POINTS], BrakeCurve *curve)
{
    if ((points == NULL) || (curve == NULL) || !BrakeParameter_IsValid(profile, parameter) ||
        (profile->weight_count != 6U))
    {
        return false;
    }

    static const uint16_t deceleration[BENCH_CURVE_POINTS] = {0U, 250U, 500U, 1000U};
    static const uint16_t base[BENCH_CURVE_POINTS] = {0U, 1500U, 3000U, 6000U};
    const uint32_t weight_scale = 70U + 10U * parameter->weight_id;
    const uint32_t level_scale = 50U + 10U * parameter->level;

    for (uint8_t index = 0U; index < BENCH_CURVE_POINTS; ++index)
    {
        const uint32_t value = (uint32_t)base[index] * weight_scale * level_scale / 10000U;
        points[index].deceleration_mg = deceleration[index];
        points[index].request = (uint16_t)((value > BRAKE_REQUEST_MAX) ? BRAKE_REQUEST_MAX : value);
    }

    const BrakeCurve candidate = {profile->profile_id, *parameter, points, BENCH_CURVE_POINTS, 100U, 50U, 20U};
    *curve = candidate;
    return BrakeRequest_CurveValid(curve);
}
