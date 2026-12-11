/**
 * @file mount_calibration.h
 * @brief 静态安装基线采集及相对纵向变化；不提供车辆运动可信许可。
 */
#ifndef ASW_MOUNT_CALIBRATION_H
#define ASW_MOUNT_CALIBRATION_H

#include "acceleration.h"

typedef enum
{
    MOUNT_IDLE,
    MOUNT_COLLECTING,
    MOUNT_BASELINE,
    MOUNT_REJECTED
} MountCalibration_Status;

typedef struct
{
    MountCalibration_Status status;
    uint8_t axis;
    int8_t sign;
    uint32_t start_ms;
    uint32_t last_ms;
    uint16_t count;
    int32_t sum;
    int32_t minimum;
    int32_t maximum;
    int32_t baseline_mg;
} MountCalibration_State;

/** @brief 操作者确认台架静置、轴方向正确后启动；旧基线立即失效。 */
bool MountCalibration_Start(MountCalibration_State *state, uint8_t axis, int8_t sign);

/** @brief 采集连续新鲜稳定样本2秒，拒绝运动、间断及非近水平纵向安装。 */
void MountCalibration_Update(MountCalibration_State *state, const Acceleration_State *sample, uint32_t now_ms);

/** @brief 相对静态基线的有符号减速度候选，仅适用于姿态不变的台架观察。 */
bool MountCalibration_Relative(const MountCalibration_State *state, const Acceleration_State *sample,
                               uint32_t now_ms, int32_t *relative_mg);

#endif /* ASW_MOUNT_CALIBRATION_H */
