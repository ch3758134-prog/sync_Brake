/**
 * @file motion_replay.h
 * @brief 确定性合成场景，Host 与 MCU 复用；不访问设备或真实运行状态。
 */
#ifndef VALIDATION_MOTION_REPLAY_H
#define VALIDATION_MOTION_REPLAY_H

#include <stdint.h>

/** @brief 返回失败位图，0表示所有合成用例通过。 */
uint32_t MotionReplay_Run(void);

#endif /* VALIDATION_MOTION_REPLAY_H */
