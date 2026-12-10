/**
 * @file system_status.c
 * @brief 候选运行状态合成，保持 HMI 故障与核心输入独立。
 */

#include "system_status.h"

#include <stddef.h>

System_Status SystemStatus_Evaluate(const System_StatusInput *input)
{
    System_Status status = {SYSTEM_UNAVAILABLE, SYSTEM_FAULT_FOUNDATION, false, false};

    if (input == NULL)
    {
        return status;
    }

    status.faults = input->faults;
    status.brake_event = (input->brake.quality == BRAKE_INPUT_VALID) && input->brake.active;

    /* 显示故障不得替代控制故障；其他未知/未裁决故障保守禁止软件候选。 */
    if ((status.faults & ~(uint32_t)SYSTEM_FAULT_DISPLAY) != 0U)
    {
        return status;
    }

    if (!input->initialization_complete)
    {
        status.availability = SYSTEM_INITIALIZING;
    }
    else if (!input->parameters_valid)
    {
        status.availability = SYSTEM_UNCONFIGURED;
    }
    else if (!input->mount_confirmed)
    {
        status.availability = SYSTEM_CALIBRATION_REQUIRED;
    }
    else if ((input->brake.quality != BRAKE_INPUT_VALID) || !input->motion_trusted)
    {
        status.availability = SYSTEM_INPUT_UNAVAILABLE;
    }
    else
    {
        status.availability = SYSTEM_CANDIDATE_READY;
    }

    return status;
}
