/**
 * @file sensor_calibration_host_test.c
 * @brief 已知六面合成夹具、独立测点及错误输入回归。
 */
#include "sensor_calibration.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const SensorCalibration_Faces faces =
    {
        {
            {1070, -30, 10}, {-970, -30, 10},
            {50, 950, 10}, {50, -1010, 10},
            {50, -30, 1010}, {50, -30, -990}
        }
    };
    SensorCalibration_Value value = {0};
    assert(SensorCalibration_Fit(&faces, &value));
    assert(value.bias_twice_mg[0] == 100 && value.span_mg[0] == 2040U);
    assert(value.bias_twice_mg[1] == -60 && value.span_mg[1] == 1960U);
    assert(value.bias_twice_mg[2] == 20 && value.span_mg[2] == 2000U);
    int32_t sample[3] = {356, -422, 810};
    assert(SensorCalibration_Apply(&value, sample, sample));
    assert(sample[0] == 300 && sample[1] == -400 && sample[2] == 800);
    const SensorCalibration_Value previous = value;
    SensorCalibration_Faces bad = faces;
    bad.face_mg[0][1] = 90;
    assert(!SensorCalibration_Fit(&bad, &value));
    bad = faces;
    bad.face_mg[0][0] = -970;
    assert(!SensorCalibration_Fit(&bad, &value));
    bad = faces;
    bad.face_mg[0][0] = INT32_MAX;
    assert(!SensorCalibration_Fit(&bad, &value));
    assert(memcmp(&value, &previous, sizeof(value)) == 0);
    assert(!SensorCalibration_Fit(NULL, &value));
    int32_t invalid[3] = {0, 0, INT32_MIN};
    assert(!SensorCalibration_Apply(&value, invalid, sample));
    assert(sample[0] == 300 && sample[1] == -400 && sample[2] == 800);
    value.span_mg[0] = 0U;
    assert(!SensorCalibration_Apply(&value, sample, sample));
    value = previous;
    value.bias_twice_mg[0] = 101;
    const int32_t half[3] = {51, -30, 10};
    assert(SensorCalibration_Apply(&value, half, sample));
    assert(sample[0] == 0 && sample[1] == 0 && sample[2] == 0);
    puts("PASS: six-face sensor calibration");
    return 0;
}
