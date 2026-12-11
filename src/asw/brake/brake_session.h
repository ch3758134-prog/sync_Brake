/**
 * @file brake_session.h
 * @brief 正常比例制动事件候选管理，仅产生逻辑请求。
 */
#ifndef ASW_BRAKE_SESSION_H
#define ASW_BRAKE_SESSION_H

#include "brake_request.h"
#include "motion_observer.h"

typedef enum
{
    BRAKE_SESSION_DISARMED,
    BRAKE_SESSION_ARMED,
    BRAKE_SESSION_ACTIVE,
    BRAKE_SESSION_INHIBITED
} BrakeSession_Phase;

typedef struct
{
    BrakeSession_Phase phase;
    BrakeRequest_State request;
    BrakeParameter_Value parameter;
    const BrakeCurve *curve; /* 会话期间由调用方保证曲线及点表不可变。 */
    uint32_t profile_id;
    uint32_t last_release_ms;
    uint32_t last_step_ms;
} BrakeSession_State;

typedef struct
{
    uint32_t max_age_ms;
    uint16_t max_uncertainty_mg;
} BrakeSession_Config;

/** @brief 初始化后必须先观察可信释放，禁止带制动信号上电直接建立候选。 */
void BrakeSession_Init(BrakeSession_State *state);

/** @brief 正向运动候选的周期处理；失效后必须重新观察可信释放。
 * @note 倒车/停车保持/故障降级暂不实现；所有清零行为仅为隔离软件候选策略。
 *       只接受同期有效快照、外部独立参考及匹配曲线；不提供实际输出许可。
 */
void BrakeSession_Update(BrakeSession_State *state, const BrakeSession_Config *config,
                         const BrakeParameter_Profile *profile, const BrakeParameter_Value *parameter,
                         const System_Status *system, const BrakeInput_Event *brake,
                         const Motion_Observation *motion, const BrakeCurve *curve, uint32_t now_ms);

#endif /* ASW_BRAKE_SESSION_H */
