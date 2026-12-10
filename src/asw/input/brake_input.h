/**
 * @file brake_input.h
 * @brief 牵引车制动输入的质量、消抖和新鲜度；不假定物理引脚及极性。
 */
#ifndef ASW_BRAKE_INPUT_H
#define ASW_BRAKE_INPUT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    BRAKE_INPUT_WAITING,
    BRAKE_INPUT_VALID,
    BRAKE_INPUT_STALE,
    BRAKE_INPUT_FAULT
} BrakeInput_Quality;

typedef struct
{
    uint32_t debounce_ms;
    uint32_t max_age_ms;
} BrakeInput_Config;

typedef struct
{
    BrakeInput_Config config;
    uint32_t last_ms;
    uint32_t candidate_ms;
    BrakeInput_Quality quality;
    bool candidate;
    bool seen;
    bool configured;
} BrakeInput_State;

typedef struct
{
    BrakeInput_Quality quality;
    bool active;
    uint32_t sample_ms;
} BrakeInput_Event;

/** @brief 调用方拥有状态；单主循环；候选消抖及新鲜度参数1..1000ms。 */
bool BrakeInput_Init(BrakeInput_State *state, const BrakeInput_Config *config);

/** @brief 输入已归一化的激活电平、独立电气质量及采样时刻。
 * @note 不可信输入立即撤销有效事件；电平变化/长间隔重新确认，不能用重复样本累计。
 */
void BrakeInput_Update(BrakeInput_State *state, bool active, bool electrical_valid, uint32_t sample_ms);

/** @brief 输出当前事件；非 VALID 时 active 恒为 false。 */
BrakeInput_Event BrakeInput_Get(const BrakeInput_State *state, uint32_t now_ms);

#endif /* ASW_BRAKE_INPUT_H */
