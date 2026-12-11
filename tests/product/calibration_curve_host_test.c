/**
 * @file calibration_curve_host_test.c
 * @brief 静态基线连续性与六档十级合成曲线回归。
 */

#include "mount_calibration.h"
#include "brake_curve_bench.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    MountCalibration_State state;
    Acceleration_State sample = {0};
    sample.quality = ACCELERATION_VALID;
    sample.stable = true;
    sample.filtered_mg[0] = 80;
    assert(MountCalibration_Start(&state, 0U, 1));

    for (uint32_t ms = 0U; ms <= 2000U; ms += 10U)
    {
        sample.read_ms = ms;
        MountCalibration_Update(&state, &sample, ms);
        MountCalibration_Update(&state, &sample, ms);
    }

    assert(state.status == MOUNT_BASELINE && state.count == 201U && state.baseline_mg == 80);
    sample.filtered_mg[0] = -220;
    sample.read_ms = 2010U;
    int32_t relative;
    assert(MountCalibration_Relative(&state, &sample, 2010U, &relative) && relative == 300);
    assert(!MountCalibration_Relative(&state, &sample, 2040U, &relative));
    assert(MountCalibration_Start(&state, 0U, 1));
    sample.stable = false;
    MountCalibration_Update(&state, &sample, 2010U);
    assert(state.status == MOUNT_REJECTED);
    const BrakeParameter_Profile profile = {1U, 6U};
    BrakeCurve_Point points[BENCH_CURVE_POINTS];
    BrakeCurve curve;
    uint16_t previous_weight = 0U;

    for (uint8_t weight = 1U; weight <= 6U; ++weight)
    {
        uint16_t previous_level = 0U;

        for (uint8_t level = 1U; level <= 10U; ++level)
        {
            const BrakeParameter_Value parameter = {weight, level};
            assert(BrakeCurveBench_Build(&profile, &parameter, points, &curve));
            assert(points[2].request >= previous_level);
            previous_level = points[2].request;

            if (level == 5U)
            {
                assert(points[2].request >= previous_weight);
                previous_weight = points[2].request;
            }
        }
    }

    puts("PASS: calibration and synthetic curve family");
    return 0;
}
