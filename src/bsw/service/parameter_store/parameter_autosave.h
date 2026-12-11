/**
 * @file parameter_autosave.h
 * @brief 参数自动提交调度；不依赖按键、LCD、MCU 或具体存储介质。
 */
#ifndef BSW_PARAMETER_AUTOSAVE_H
#define BSW_PARAMETER_AUTOSAVE_H

#include "parameter_store.h"

typedef enum
{
    PARAMETER_AUTOSAVE_IDLE,
    PARAMETER_AUTOSAVE_PENDING,
    PARAMETER_AUTOSAVE_SAVED,
    PARAMETER_AUTOSAVE_RETRY,
    PARAMETER_AUTOSAVE_FAULT
} ParameterAutosave_Result;

typedef struct
{
    ParameterStore_Value value;
    uint32_t since_ms;
    uint32_t delay_ms;
    bool pending;
    bool retried;
    bool fault;
} ParameterAutosave_State;

/** @brief 初始化调度器；调用方必须先完成存储加载。 */
void ParameterAutosave_Init(ParameterAutosave_State *state);

/** @brief 替换待提交快照；确认类立即安排，连续调整合并500ms。
 * @note 故障锁存后拒绝调度；已有重试预算不会因新参数而恢复。
 */
bool ParameterAutosave_Queue(ParameterAutosave_State *state, const ParameterStore_Value *value,
                             uint32_t now_ms, bool immediate);

/** @brief 单主循环维护任务；无许可不擦写。
 * @note 后端同步执行。失败先读回，确认未提交且旧记录安全才允许一次延时重试。
 *       FAULT锁存；首次记录损坏或版本冲突不自动擦除。
 */
ParameterAutosave_Result ParameterAutosave_Run(ParameterAutosave_State *state,
                                               const ParameterStore_Backend *backend,
                                               uint32_t now_ms, bool maintenance_allowed);

#endif /* BSW_PARAMETER_AUTOSAVE_H */
