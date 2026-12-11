/**
 * @file sim_link.h
 * @brief SIL/PIL 共用固定帧、序号和算法输入输出合同。
 */
#ifndef VALIDATION_SIM_LINK_H
#define VALIDATION_SIM_LINK_H

#include "proportional_candidate.h"

#define SIM_INPUT_BYTES (32U)
#define SIM_OUTPUT_BYTES (40U)

typedef struct
{
    BrakeInput_State brake;
    EventRelative_State relative;
    Proportional_State control;
    Proportional_Config config;
    BrakeParameter_Value parameter;
    uint32_t sequence;
    uint32_t tick;
    uint8_t mode;
    bool initialized;
} SimLink_State;

/** @brief 清除全部仿真状态（包括独占的Acceleration滤波器）。 */
void SimLink_Reset(SimLink_State *state);

/** @brief 固定小端协议；处理一个完整帧，任何拒绝均撤销会话，必须重新RESET。
 * @note 不访问硬件、NVM、HMI或真实运行状态；仅专用SIL/PIL入口可调用。
 */
void SimLink_Process(SimLink_State *state, const uint8_t input[SIM_INPUT_BYTES],
                     uint8_t output[SIM_OUTPUT_BYTES]);

uint16_t SimLink_Crc(const uint8_t *data, uint8_t size);

#endif /* VALIDATION_SIM_LINK_H */
