/**
 * @file sim_link.c
 * @brief 解析仿真帧、执行真实C信号链并编码可追踪的逻辑输出。
 */

#include "sim_link.h"

#include <string.h>

static uint16_t Get16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8U));
}

static uint32_t Get32(const uint8_t *p)
{
    return (uint32_t)Get16(p) | ((uint32_t)Get16(&p[2]) << 16U);
}

static int32_t Signed16(const uint8_t *p)
{
    const uint32_t v = Get16(p);
    return (v >= 32768U) ? (int32_t)v - 65536 : (int32_t)v;
}

static void Put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8U);
}

static void Put32(uint8_t *p, uint32_t v)
{
    Put16(p, (uint16_t)v);
    Put16(&p[2], (uint16_t)(v >> 16U));
}

uint16_t SimLink_Crc(const uint8_t *data, uint8_t size)
{
    uint16_t crc = 0xFFFFU;

    for (uint8_t i = 0U; i < size; ++i)
    {
        crc ^= (uint16_t)data[i] << 8U;

        for (uint8_t bit = 0U; bit < 8U; ++bit)
        {
            crc = (uint16_t)((crc << 1U) ^ (((crc & 0x8000U) != 0U) ? 0x1021U : 0U));
        }
    }

    return crc;
}

void SimLink_Reset(SimLink_State *state)
{
    *state = (SimLink_State){0};
    Acceleration_Init();
    EventRelative_Init(&state->relative);
    const BrakeInput_Config config = {10U, 25U};
    (void)BrakeInput_Init(&state->brake, &config);
}

/* 错误位仅为试验合同：1协议、2加速度、4Brake、8电气质量、
 * 16合成电压范围、32合成电流上限、64相对基线不可用。非量产保护阈值。
 */
void SimLink_Process(SimLink_State *state, const uint8_t input[SIM_INPUT_BYTES],
                     uint8_t output[SIM_OUTPUT_BYTES])
{
    memset(output, 0, SIM_OUTPUT_BYTES);
    output[0] = 0x5AU;
    output[1] = 0xA5U;
    output[2] = 1U;
    const uint32_t seq = Get32(&input[4]);
    const uint32_t tick = Get32(&input[8]);
    Put32(&output[4], seq);
    Put32(&output[8], tick);
    const BrakeParameter_Value parameter = {input[25], input[26]};
    const uint8_t mode = input[27];
    const uint8_t flags = input[24];
    const bool header = (input[0] == 0xA5U) && (input[1] == 0x5AU) && (input[2] == 1U) &&
                        (input[28] == 0U) && (input[29] == 0U) && (mode <= 1U) &&
                        ((flags & 0xC0U) == 0U) && (Get16(&input[30]) == SimLink_Crc(input, 30U));

    if (!header)
    {
        SimLink_Reset(state);
        output[3] = 2U;
    }
    else if (input[3] == 0U)
    {
        SimLink_Reset(state);
        state->initialized = (seq == 0U) && (tick == 0U) && Proportional_BenchConfig(&parameter, &state->config);
        state->parameter = parameter;
        state->mode = mode;
        output[3] = state->initialized ? 1U : 2U;
    }
    else if ((input[3] != 1U) || !state->initialized || (seq != state->sequence + 1U) ||
             (tick - state->tick != 10U) || (mode != state->mode) ||
             (parameter.weight_id != state->parameter.weight_id) || (parameter.level != state->parameter.level))
    {
        SimLink_Reset(state);
        output[3] = 2U;
    }
    else
    {
        state->sequence = seq;
        state->tick = tick;
        const int32_t xyz[3] = {Signed16(&input[12]), Signed16(&input[14]), Signed16(&input[16])};
        const bool raw_active = (flags & 1U) != 0U;
        const bool raw_valid = (flags & 4U) != 0U;

        if ((flags & 2U) != 0U)
        {
            Acceleration_Update(xyz, tick, (flags & 16U) != 0U);
        }
        else if ((flags & 32U) == 0U)
        {
            Acceleration_Invalidate(ACCELERATION_FAULT);
        }

        const Acceleration_State sample = Acceleration_Get(tick);
        BrakeInput_Update(&state->brake, raw_active, raw_valid, tick);
        const BrakeInput_Event brake = BrakeInput_Get(&state->brake, tick);
        const Motion_Mount mount = {{MOTION_VECTOR_ONE, 0, 0}, {0, 0, 0}, true};
        const Motion_Observation motion = MotionObserver_Evaluate(&sample, &mount, NULL, tick, 30U, 0U);
        EventRelative_Update(&state->relative, &motion, sample.stable, raw_active, raw_valid, &brake, tick);
        uint16_t faults = motion.projection_valid ? 0U : 2U;
        faults |= raw_valid ? 0U : 4U;
        faults |= ((flags & 8U) != 0U) ? 0U : 8U;
        const uint16_t supply = Get16(&input[18]);
        const uint16_t voltage = Get16(&input[20]);
        const uint16_t current = Get16(&input[22]);
        faults |= ((supply < 9000U) || (supply > 16000U) || (voltage > supply + 500U)) ? 16U : 0U;
        faults |= (current > 30000U) ? 32U : 0U;

        if ((mode == 1U) && raw_active && !state->relative.relative_valid &&
            (brake.quality == BRAKE_INPUT_VALID))
        {
            faults |= 64U;
        }

        const int32_t effort = (mode == 0U) ? -motion.force_mg : state->relative.relative_mg;
        Proportional_Step(&state->control, &state->config, &brake, raw_active, faults == 0U, effort);

        for (uint8_t axis = 0U; axis < 3U; ++axis)
        {
            Put16(&output[12U + axis * 2U], (uint16_t)sample.filtered_mg[axis]);
        }

        Put16(&output[18], (uint16_t)motion.force_mg);
        Put16(&output[20], (uint16_t)state->relative.relative_mg);
        Put16(&output[22], state->control.minimum);
        Put16(&output[24], state->control.proportional);
        Put16(&output[26], state->control.target);
        Put16(&output[28], state->control.request);
        Put16(&output[30], faults);
        output[32] = (uint8_t)sample.quality;
        output[33] = state->control.phase;
        output[34] = state->relative.relative_valid ? 1U : 0U;
        output[35] = mode;
    }

    if (output[3] == 2U)
    {
        Put16(&output[30], 1U);
    }

    Put16(&output[38], SimLink_Crc(output, 38U));
}
