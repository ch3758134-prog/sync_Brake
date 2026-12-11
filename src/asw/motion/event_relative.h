/**
 * @file event_relative.h
 * @brief 单加速度计事件相对比力研究；不输出车辆减速度可信标志。
 */
#ifndef ASW_EVENT_RELATIVE_H
#define ASW_EVENT_RELATIVE_H

#include "motion_observer.h"
#include "brake_input.h"

#define EVENT_RELATIVE_WINDOW (20U)

typedef enum
{
    EVENT_RELATIVE_WAITING,
    EVENT_RELATIVE_BASELINE,
    EVENT_RELATIVE_FROZEN,
    EVENT_RELATIVE_REJECTED
} EventRelative_Phase;

typedef struct
{
    EventRelative_Phase phase;
    int32_t values[EVENT_RELATIVE_WINDOW];
    uint32_t stamps[EVENT_RELATIVE_WINDOW];
    uint8_t count;
    uint8_t next;
    uint32_t last_sample_ms;
    uint32_t event_ms;
    int32_t baseline_mg;
    int32_t relative_mg;
    bool relative_valid; /* 仅数学相对量有效，永远不是实际减速度许可。 */
} EventRelative_State;

void EventRelative_Init(EventRelative_State *state);

/** @brief 从同一时基的投影与制动输入收集/冻结短时基线。
 * @note raw_active 为消抖前的归一化电平；raw_valid 为电气质量。
 *       先见可信释放；原始上升沿冻结，确认制动后才报告相对量。
 *       stable 仅作低变化候选筛选，无停车/匀速/坡度保证。
 *       参数仅用于合成和离线研究；不连接实际制动请求。
 */
void EventRelative_Update(EventRelative_State *state, const Motion_Observation *motion, bool stable,
                          bool raw_active, bool raw_valid, const BrakeInput_Event *brake, uint32_t now_ms);

#endif /* ASW_EVENT_RELATIVE_H */
