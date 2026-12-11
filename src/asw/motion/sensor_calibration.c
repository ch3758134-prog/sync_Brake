/**
 * @file sensor_calibration.c
 * @brief 有界定点两点校正，保留半mg偏置精度。
 */

#include "sensor_calibration.h"

#include <stddef.h>

static bool Valid(const SensorCalibration_Value *value)
{
    if (value == NULL)
    {
        return false;
    }

    for (uint8_t axis = 0U; axis < 3U; ++axis)
    {
        if ((value->bias_twice_mg[axis] < -400) || (value->bias_twice_mg[axis] > 400) ||
            (value->span_mg[axis] < 1600U) || (value->span_mg[axis] > 2400U))
        {
            return false;
        }
    }

    return true;
}

bool SensorCalibration_Fit(const SensorCalibration_Faces *faces, SensorCalibration_Value *out)
{
    if ((faces == NULL) || (out == NULL))
    {
        return false;
    }

    SensorCalibration_Value value = {0};

    for (uint8_t face = 0U; face < 6U; ++face)
    {
        for (uint8_t axis = 0U; axis < 3U; ++axis)
        {
            if ((faces->face_mg[face][axis] < -1500) || (faces->face_mg[face][axis] > 1500))
            {
                return false;
            }
        }
    }

    for (uint8_t axis = 0U; axis < 3U; ++axis)
    {
        const int32_t positive = faces->face_mg[axis * 2U][axis];
        const int32_t negative = faces->face_mg[axis * 2U + 1U][axis];
        const int32_t span = positive - negative;

        if ((span < 1600) || (span > 2400))
        {
            return false;
        }

        value.bias_twice_mg[axis] = positive + negative;
        value.span_mg[axis] = (uint16_t)span;
    }

    if (!Valid(&value))
    {
        return false;
    }

    /* 六面交叉分量检查：不能把错误姿态或明显轴间误差当成有效拟合。 */
    for (uint8_t face = 0U; face < 6U; ++face)
    {
        int32_t corrected[3];

        if (!SensorCalibration_Apply(&value, faces->face_mg[face], corrected))
        {
            return false;
        }

        for (uint8_t axis = 0U; axis < 3U; ++axis)
        {
            if ((axis != face / 2U) && ((corrected[axis] < -50) || (corrected[axis] > 50)))
            {
                return false;
            }
        }
    }

    *out = value;
    return true;
}

bool SensorCalibration_Apply(const SensorCalibration_Value *value, const int32_t raw[3], int32_t corrected[3])
{
    if (!Valid(value) || (raw == NULL) || (corrected == NULL))
    {
        return false;
    }

    int32_t result[3];

    for (uint8_t axis = 0U; axis < 3U; ++axis)
    {
        if ((raw[axis] < -16000) || (raw[axis] > 16000))
        {
            return false;
        }

        /* 最大绝对分子32400000；对称舍入，避免浮点及半mg偏置截断。 */
        const int32_t n = (2 * raw[axis] - value->bias_twice_mg[axis]) * 1000;
        const int32_t d = value->span_mg[axis];
        result[axis] = (n >= 0) ? (n + d / 2) / d : (n - d / 2) / d;

        if ((result[axis] < -16000) || (result[axis] > 16000))
        {
            return false;
        }
    }

    for (uint8_t axis = 0U; axis < 3U; ++axis)
    {
        corrected[axis] = result[axis];
    }

    return true;
}
