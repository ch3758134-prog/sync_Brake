/**
 * @file vehicle_motion.h
 * @brief 轴对齐安装坐标投影及可信重力参考的纵向估计候选。
 */
#ifndef ASW_VEHICLE_MOTION_H
#define ASW_VEHICLE_MOTION_H

#include "acceleration.h"

typedef struct
{
    uint8_t forward_axis;  /* 0=X, 1=Y, 2=Z；仅支持已确认轴对齐安装。 */
    int8_t forward_sign;   /* +1/-1，正向车辆坐标。 */
    int32_t bias_mg;       /* 已独立标定的车辆纵向零偏。 */
    bool confirmed;
} VehicleMotion_Mount;

typedef struct
{
    int32_t projected_gravity_mg; /* 正向坐标中的重力相关测量分量，不是坡角。 */
    uint32_t sample_ms;
    bool valid;
    bool forward_confirmed;      /* 独立车辆方向依据，不从加速度稳定推断。 */
} VehicleMotion_Reference;

typedef struct
{
    int32_t specific_force_mg;
    int32_t deceleration_mg;     /* 正为减速；仅 trusted 时有效。 */
    uint32_t sample_ms;
    bool projection_valid;
    bool trusted;
} VehicleMotion_State;

/** @brief 坐标投影及偏置修正；只在独立重力和前进方向参考有效时发布减速度。
 * @note 不实现坡度估计、自动校准或倒车推断。max_age_ms 由上层试验配置，1..1000。
 *       缺少参考时可显示投影，但不得将其作为比例制动输入。
 */
VehicleMotion_State VehicleMotion_Evaluate(const Acceleration_State *acceleration,
                                           const VehicleMotion_Mount *mount,
                                           const VehicleMotion_Reference *reference,
                                           uint32_t now_ms, uint32_t max_age_ms);

#endif /* ASW_VEHICLE_MOTION_H */
