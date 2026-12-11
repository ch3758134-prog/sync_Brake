/**
 * @file brake_cycle.h
 * @brief 共用制动候选周期入口；不拥有硬件或实际执行权限。
 */
#ifndef ASW_BRAKE_CYCLE_H
#define ASW_BRAKE_CYCLE_H

#include "proportional_candidate.h"
#include "motion_observer.h"

#define BRAKE_CYCLE_PERIOD_MS (10U)
#define BRAKE_CYCLE_MAX_GAP_MS (25U)

typedef struct
{
    bool active;
    bool electrical_valid;
    uint32_t sample_ms;
} BrakeCycle_Input;

typedef struct
{
    BrakeInput_State input;
    BrakeInput_Event event;
    Proportional_State control;
    Proportional_Config snapshot;
    uint32_t last_ms;
    bool started;
    bool snapshot_valid;
} BrakeCycle_State;

/** @brief 调用者独占状态；初始化不产生请求。 */
bool BrakeCycle_Init(BrakeCycle_State *state);

/** @brief 周期候选计算；真实、模拟使用独立实例。NULL表示缺失，不伪造释放。
 * @note config须由调用者确认适用，motion须来自已确认安装的投影。
 *       可信释放时更新参数快照；活动期保持快照，失效或时间异常撤销。
 *       仅10..24ms间隔接受一步，不追赶；不承诺硬实时及产品故障策略。
 *       request为无量纲研究请求，绝无硬件执行许可。
 */
void BrakeCycle_Run(BrakeCycle_State *state, const BrakeCycle_Input *raw,
                    const Motion_Observation *motion, const Proportional_Config *config,
                    bool blocked, uint32_t now_ms);

#endif /* ASW_BRAKE_CYCLE_H */
