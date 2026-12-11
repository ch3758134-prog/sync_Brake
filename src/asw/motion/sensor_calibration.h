/**
 * @file sensor_calibration.h
 * @brief 六面夹具均值的零偏与灵敏度计算；不推断车辆安装或静止。
 */
#ifndef ASW_SENSOR_CALIBRATION_H
#define ASW_SENSOR_CALIBRATION_H

#include <stdbool.h>
#include <stdint.h>

/* 顺序 +X,-X,+Y,-Y,+Z,-Z；每面为未校准的三轴mg均值。 */
typedef struct
{
    int32_t face_mg[6][3];
} SensorCalibration_Faces;

typedef struct
{
    int32_t bias_twice_mg[3];
    uint16_t span_mg[3];
} SensorCalibration_Value;

/** @brief 已知夹具姿态下计算对角线模型；试验筛选范围，不是生产公差。
 * @note 调用者负责夹具、稳定采集、温度、身份及原始证据；拒绝不修改输出。
 */
bool SensorCalibration_Fit(const SensorCalibration_Faces *faces, SensorCalibration_Value *out);

/** @brief 原始mg校正，应位于滤波之前；拒绝不修改输出，允许输入输出同址。
 * @note 数值有效不等于标定已批准；不处理饱和恢复、轴间耦合或动态姿态。
 */
bool SensorCalibration_Apply(const SensorCalibration_Value *value, const int32_t raw[3], int32_t corrected[3]);

#endif /* ASW_SENSOR_CALIBRATION_H */
