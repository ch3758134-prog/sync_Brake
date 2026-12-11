/**
 * @file proportional_candidate.c
 * @brief 合成起始参与、比例增益、限幅及请求动态响应。
 */

#include "proportional_candidate.h"

#include <stddef.h>

bool Proportional_BenchConfig(const BrakeParameter_Value *parameter, Proportional_Config *config)
{
    const BrakeParameter_Profile profile = {1U, 6U};

    if ((config == NULL) || !BrakeParameter_IsValid(&profile, parameter))
    {
        return false;
    }

    /* 仅扫描用的合成尺度，不能映射为真实制动力或产品标定。 */
    const uint32_t scale = (70U + 10U * parameter->weight_id) * (50U + 10U * parameter->level);
    const Proportional_Config value =
    {
        (uint16_t)(500U * scale / 10000U), (uint16_t)(6000U * scale / 10000U),
        10000U, 600U, 1000U, 20U
    };
    *config = value;
    return true;
}

static void Clear(Proportional_State *state, uint8_t phase)
{
    *state = (Proportional_State){0};
    state->phase = phase;
}

void Proportional_Step(Proportional_State *state, const Proportional_Config *config,
                       const BrakeInput_Event *brake, bool raw_active, bool valid, int32_t effort_mg)
{
    if (state == NULL)
    {
        return;
    }

    if ((config == NULL) || (brake == NULL) || !valid ||
        (config->maximum > 10000U) || (config->minimum > config->maximum) ||
        (config->rise_per_step == 0U) || (config->fall_per_step == 0U) ||
        (effort_mg < -16000) || (effort_mg > 16000))
    {
        Clear(state, 3U);
        return;
    }

    if (!raw_active && (brake->quality == BRAKE_INPUT_VALID) && !brake->active)
    {
        Clear(state, 1U);
        return;
    }

    if (raw_active && (brake->quality == BRAKE_INPUT_WAITING) && (state->phase == 1U))
    {
        return;
    }

    if (!raw_active || (brake->quality != BRAKE_INPUT_VALID) || !brake->active ||
        ((state->phase != 1U) && (state->phase != 2U)))
    {
        Clear(state, 3U);
        return;
    }

    state->phase = 2U;
    state->minimum = config->minimum;
    const uint32_t effort = (effort_mg > config->deadband_mg) ?
                            (uint32_t)(effort_mg - config->deadband_mg) : 0U;
    const uint32_t prop = effort * config->gain_per_g / 1000U;
    state->proportional = (uint16_t)((prop > 10000U) ? 10000U : prop);
    const uint32_t total = (uint32_t)state->minimum + prop;
    state->target = (uint16_t)((total > config->maximum) ? config->maximum : total);

    if (state->target >= state->request)
    {
        const uint32_t limit = (uint32_t)state->request + config->rise_per_step;
        state->request = (uint16_t)((state->target < limit) ? state->target : limit);
    }
    else
    {
        const uint32_t delta = (uint32_t)state->request - state->target;
        state->request = (delta > config->fall_per_step) ?
                         (uint16_t)(state->request - config->fall_per_step) : state->target;
    }
}
