/**
 * @file acceleration_host_test.c
 * @brief ASW 加速度处理的确定性 Host 回归。
 */

#include "acceleration.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    Acceleration_Init();
    assert(Acceleration_Get(0U).quality == ACCELERATION_WAITING);

    const int32_t upright[3] = {0, 0, 1000};
    const int32_t inverted[3] = {0, 0, -1000};

    for (uint32_t ms = 0U; ms <= 500U; ms += 10U)
    {
        Acceleration_Update(upright, ms, false);
        assert(Acceleration_Get(ms).stable == (ms >= 500U));
    }

    Acceleration_Update(inverted, 510U, false);
    Acceleration_State result = Acceleration_Get(510U);
    assert(!result.stable);
    assert(result.raw_mg[2] == -1000);
    assert(result.filtered_mg[2] == 600);

    for (uint32_t ms = 520U; ms <= 1010U; ms += 10U)
    {
        Acceleration_Update(inverted, ms, false);
    }

    result = Acceleration_Get(1010U);
    assert(result.stable);
    assert(result.filtered_mg[2] <= -999);
    assert(Acceleration_Get(1109U).quality == ACCELERATION_VALID);
    result = Acceleration_Get(1110U);
    assert(result.quality == ACCELERATION_STALE);
    assert(result.filtered_mg[2] == 0);

    Acceleration_Update(upright, 1111U, false);
    assert(!Acceleration_Get(1111U).stable);
    assert(Acceleration_Get(1111U).filtered_mg[2] == 1000);
    Acceleration_Update(inverted, 1142U, false);
    assert(Acceleration_Get(1142U).filtered_mg[2] == -1000);
    Acceleration_Update(upright, 1142U, false);
    assert(Acceleration_Get(1142U).raw_mg[2] == -1000);

    Acceleration_Update(upright, 1152U, true);
    assert(Acceleration_Get(1152U).quality == ACCELERATION_LIMIT);
    Acceleration_Invalidate(ACCELERATION_FAULT);
    assert(Acceleration_Get(1153U).quality == ACCELERATION_FAULT);

    const int32_t outside[3] = {16001, 0, 0};
    Acceleration_Update(outside, 1162U, false);
    assert(Acceleration_Get(1162U).quality == ACCELERATION_FAULT);

    Acceleration_Init();
    Acceleration_Update(upright, UINT32_MAX - 5U, false);
    Acceleration_Update(inverted, 4U, false);
    assert(Acceleration_Get(4U).filtered_mg[2] == 600);
    assert(Acceleration_Get(104U).quality == ACCELERATION_STALE);

    const int32_t zero[3] = {0, 0, 0};
    Acceleration_Init();

    for (uint32_t ms = 0U; ms <= 600U; ms += 10U)
    {
        Acceleration_Update(zero, ms, false);
    }

    assert(!Acceleration_Get(600U).stable);
    puts("PASS: acceleration signal processing");
    return 0;
}
