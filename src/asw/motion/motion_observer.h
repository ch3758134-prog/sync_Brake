/**
 * @file motion_observer.h
 * @brief 三维前向投影、独立参考与纵向减速度候选；不推断车速或执行许可。
 */
#ifndef ASW_MOTION_OBSERVER_H
#define ASW_MOTION_OBSERVER_H

#include "acceleration.h"

#define MOTION_VECTOR_ONE (16384)

typedef enum
{
    MOTION_DIRECTION_UNKNOWN,
    MOTION_DIRECTION_STOPPED,
    MOTION_DIRECTION_FORWARD,
    MOTION_DIRECTION_REVERSE
} Motion_Direction;

typedef struct
{
    int16_t forward_q14[3]; /* 车辆前向单位向量在传感器坐标系中的表示。 */
    int32_t bias_mg[3];    /* 独立标定的各轴零偏。 */
    bool confirmed;
} Motion_Mount;

typedef struct
{
    int32_t gravity_mg;   /* 独立来源的前向重力相关分量，不能由当前加速度伪造。 */
    uint16_t uncertainty_mg; /* 外部验证的参考误差界，含姿态、标定及同步误差。 */
    uint32_t sample_ms;
    Motion_Direction direction;
    bool valid;
} Motion_Reference;

typedef struct
{
    uint32_t sample_ms;
    uint32_t reference_ms; /* estimate_valid 时的独立参考时间戳。 */
    int32_t force_mg;
    int32_t deceleration_mg;
    int32_t lower_mg;
    int32_t upper_mg;
    Motion_Direction direction;
    bool projection_valid;
    bool estimate_valid;
} Motion_Observation;

/** @brief 固定安装方向投影；独立参考缺失/过期时只发布比力。
 * @note 参考误差与测量误差由调用方独立验证；区间只是给定误差假设下的结果。
 *       方向 UNKNOWN/STOPPED 不发布运动减速度；前进/倒车均以减速为正。
 *       max_age_ms 为两输入新鲜度及最大时间差；不用于实际功率许可。
 */
Motion_Observation MotionObserver_Evaluate(const Acceleration_State *sample, const Motion_Mount *mount,
                                           const Motion_Reference *reference, uint32_t now_ms,
                                           uint32_t max_age_ms, uint16_t sensor_uncertainty_mg);

#endif /* ASW_MOTION_OBSERVER_H */
