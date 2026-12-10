/**
 * @file system_status.h
 * @brief 独立表达控制候选可用性、输入事件、故障及输出观测。
 */
#ifndef ASW_SYSTEM_STATUS_H
#define ASW_SYSTEM_STATUS_H

#include "brake_input.h"

typedef enum
{
    SYSTEM_INITIALIZING,
    SYSTEM_UNCONFIGURED,
    SYSTEM_CALIBRATION_REQUIRED,
    SYSTEM_INPUT_UNAVAILABLE,
    SYSTEM_CANDIDATE_READY,
    SYSTEM_UNAVAILABLE
} System_Availability;

enum
{
    SYSTEM_FAULT_FOUNDATION = 1U << 0,
    SYSTEM_FAULT_PARAMETER = 1U << 1,
    SYSTEM_FAULT_BRAKE_INPUT = 1U << 2,
    SYSTEM_FAULT_ACCELERATION = 1U << 3,
    SYSTEM_FAULT_DISPLAY = 1U << 4,
    SYSTEM_FAULT_STORAGE = 1U << 5
};

typedef struct
{
    bool initialization_complete;
    bool parameters_valid;
    bool mount_confirmed;
    bool motion_trusted;
    BrakeInput_Event brake;
    uint32_t faults;       /* 由各诊断所有者提交，不在此自动清除。 */
} System_StatusInput;

typedef struct
{
    System_Availability availability;
    uint32_t faults;
    bool brake_event;
    bool output_verified;  /* 当前纯软件阶段永远 false。 */
} System_Status;

/** @brief 仅评估软件候选可用性；不生成硬件执行许可或故障恢复策略。 */
System_Status SystemStatus_Evaluate(const System_StatusInput *input);

#endif /* ASW_SYSTEM_STATUS_H */
