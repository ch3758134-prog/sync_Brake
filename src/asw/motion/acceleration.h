/**
 * @file acceleration.h
 * @brief 传感器坐标系加速度信号处理；不依赖 MCU、设备型号或制动输出。
 */
#ifndef ASW_MOTION_ACCELERATION_H
#define ASW_MOTION_ACCELERATION_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    ACCELERATION_WAITING,
    ACCELERATION_VALID,
    ACCELERATION_STALE,
    ACCELERATION_FAULT,
    ACCELERATION_LIMIT
} Acceleration_Quality;

typedef struct
{
    int32_t raw_mg[3];
    int32_t filtered_mg[3];
    uint32_t read_ms;
    Acceleration_Quality quality;
    bool stable;
} Acceleration_State;

/** @brief 单主循环调用；清除历史数据及滤波状态。 */
void Acceleration_Init(void);

/** @brief 输入 XYZ（mg，范围 ±16000）、读取完成时间及量程端点标志。
 * @note 同一毫秒的重复输入不更新滤波；间隔过大时重新建立滤波历史。
 *       stable 仅代表近重力量级且输入变化小，不能证明车辆静止。
 */
void Acceleration_Update(const int32_t xyz_mg[3], uint32_t read_ms, bool at_limit);

/** @brief 显式撤销有效数据；原因限 STALE、FAULT、LIMIT。 */
void Acceleration_Invalidate(Acceleration_Quality reason);

/** @brief 获取快照并检查时效；非 VALID 的数值清零，不得用于控制。 */
Acceleration_State Acceleration_Get(uint32_t now_ms);

#endif /* ASW_MOTION_ACCELERATION_H */
