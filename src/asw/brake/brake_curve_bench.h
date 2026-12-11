/**
 * @file brake_curve_bench.h
 * @brief 台架专用合成曲线族，不是产品标定或PWM映射。
 */
#ifndef ASW_BRAKE_CURVE_BENCH_H
#define ASW_BRAKE_CURVE_BENCH_H

#include "brake_request.h"

#define BENCH_CURVE_POINTS (4U)

/** @brief 为六重量档、十等级生成单调合成曲线，仅供隔离数学验证。 */
bool BrakeCurveBench_Build(const BrakeParameter_Profile *profile, const BrakeParameter_Value *parameter,
                           BrakeCurve_Point points[BENCH_CURVE_POINTS], BrakeCurve *curve);

#endif /* ASW_BRAKE_CURVE_BENCH_H */
