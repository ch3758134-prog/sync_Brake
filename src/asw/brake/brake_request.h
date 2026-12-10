/**
 * @file brake_request.h
 * @brief 仅用于 Host 和隔离台架的逻辑制动请求候选，不包含执行接口。
 */
#ifndef ASW_BRAKE_REQUEST_H
#define ASW_BRAKE_REQUEST_H

#include "brake_parameter.h"
#include "system_status.h"
#include "vehicle_motion.h"

#define BRAKE_REQUEST_MAX (10000U)
#define BRAKE_CURVE_MAX_POINTS (16U)

typedef struct
{
    uint16_t deceleration_mg;
    uint16_t request;     /* 逻辑强度0..10000，不是 PWM、电流或机械力。 */
} BrakeCurve_Point;

typedef struct
{
    uint32_t profile_id;
    BrakeParameter_Value parameter;
    const BrakeCurve_Point *points;
    uint8_t count;
    uint16_t rise_per_ms;
    uint16_t fall_per_ms;
    uint32_t max_step_ms;
} BrakeCurve;

typedef struct
{
    uint16_t request;
    bool active;
} BrakeRequest_State;

/** @brief 验证单条外部候选曲线；起点0mg、横轴递增、纵轴非降，禁止内置实车标定。 */
bool BrakeRequest_CurveValid(const BrakeCurve *curve);

/** @brief 显式选择与 profile/重量档/等级匹配的曲线，线性插值及有界变化率。
 * @note 仅虚拟请求。无可信事件、输入质量、曲线、参数或时间时清除候选。
 *       dt_ms 由单一调用者提供；释放后清零是台架逻辑，不定义实车关断时序。
 */
BrakeRequest_State BrakeRequest_Step(BrakeRequest_State previous, const BrakeParameter_Profile *profile,
                                     const BrakeParameter_Value *parameter, const System_Status *system,
                                     const VehicleMotion_State *motion, const BrakeCurve *curve,
                                     uint32_t dt_ms);

#endif /* ASW_BRAKE_REQUEST_H */
