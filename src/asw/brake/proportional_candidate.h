/**
 * @file proportional_candidate.h
 * @brief 单传感器比例制动研究候选；无执行许可或硬件输出。
 */
#ifndef ASW_PROPORTIONAL_CANDIDATE_H
#define ASW_PROPORTIONAL_CANDIDATE_H

#include "brake_parameter.h"
#include "event_relative.h"

typedef struct
{
    uint16_t minimum;
    uint16_t gain_per_g;
    uint16_t maximum;
    uint16_t rise_per_step;
    uint16_t fall_per_step;
    uint16_t deadband_mg;
} Proportional_Config;

typedef struct
{
    uint16_t minimum;
    uint16_t proportional;
    uint16_t target;
    uint16_t request;
    uint8_t phase; /* 0等待释放，1已武装，2活动，3拒绝；仅仿真。 */
} Proportional_State;

/** @brief 仅构造合成试验参数，不是产品标定。 */
bool Proportional_BenchConfig(const BrakeParameter_Value *parameter, Proportional_Config *config);

/** @brief 固定10ms仿真周期；直接比力/事件相对量均不是可信车辆减速度。
 * @note 不识别真实方向或停车；失效清零及重武装仅用于隔离候选。
 *       无任何物理输出接口。会话参数由调用者在开始前固定。
 */
void Proportional_Step(Proportional_State *state, const Proportional_Config *config,
                       const BrakeInput_Event *brake, bool raw_active, bool valid, int32_t effort_mg);

#endif /* ASW_PROPORTIONAL_CANDIDATE_H */
