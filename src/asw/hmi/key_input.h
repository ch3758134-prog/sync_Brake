/**
 * @file key_input.h
 * @brief 单键消抖及短按/长按事件；不绑定 GPIO 或产品功能。
 */
#ifndef ASW_KEY_INPUT_H
#define ASW_KEY_INPUT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    KEY_EVENT_NONE,
    KEY_EVENT_SHORT,
    KEY_EVENT_LONG,
    KEY_EVENT_FAULT
} KeyInput_Event;

typedef struct
{
    uint32_t candidate_ms;
    uint32_t pressed_ms;
    uint32_t last_ms;
    bool seen;
    bool candidate;
    bool pressed;
    bool armed;
    bool long_sent;
} KeyInput_State;

/** @brief 清除历史；初次稳定释放后才允许操作。 */
void KeyInput_Init(KeyInput_State *state);

/** @brief 每次提交归一化电平、质量、时间；候选台架参数30ms/600ms/10s。
 * @note 采样间隔>50ms或读取失败撤销操作，释放后重新武装；不自动连发。
 *       多键冲突及逻辑动作映射由面板适配负责；不用于手动制动。
 */
KeyInput_Event KeyInput_Update(KeyInput_State *state, bool pressed, bool valid, uint32_t now_ms);

#endif /* ASW_KEY_INPUT_H */
