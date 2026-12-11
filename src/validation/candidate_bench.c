/**
 * @file candidate_bench.c
 * @brief 合成滤波后样本及Brake序列，复用真实投影/输入/比例计算。
 */

#include "candidate_bench.h"

#include <stddef.h>

#define STEP_MS (10U)
#define STEP_COUNT (700U)

bool CandidateBench_Start(CandidateBench_State *state, BrakeParameter_Value parameter,
                          bool inject_fault, uint32_t now_ms)
{
    Proportional_Config config;
    const BrakeInput_Config timing = {10U, 25U};

    if ((state == NULL) || (state->status == CANDIDATE_BENCH_RUNNING) ||
        !StudyProfile_Resolve(STUDY_PROFILE_ID, parameter, &config))
    {
        return false;
    }

    *state = (CandidateBench_State){0};
    state->parameter = parameter;
    state->config = config;
    state->inject_fault = inject_fault;
    state->last_ms = now_ms;
    (void)BrakeInput_Init(&state->input, &timing);
    state->status = CANDIDATE_BENCH_RUNNING;
    return true;
}

void CandidateBench_Cancel(CandidateBench_State *state)
{
    if ((state != NULL) && (state->status == CANDIDATE_BENCH_RUNNING))
    {
        state->control = (Proportional_State){0};
        state->status = CANDIDATE_BENCH_ABORTED;
    }
}

void CandidateBench_Run(CandidateBench_State *state, uint32_t now_ms)
{
    if ((state == NULL) || (state->status != CANDIDATE_BENCH_RUNNING))
    {
        return;
    }

    const uint32_t elapsed = now_ms - state->last_ms;

    if (elapsed >= 50U)
    {
        CandidateBench_Cancel(state);
        return;
    }

    if (elapsed < STEP_MS)
    {
        return;
    }

    state->last_ms = now_ms;
    ++state->step;
    const uint32_t tick = (uint32_t)state->step * STEP_MS;
    const bool active = (tick >= 1000U) && (tick < 5000U);
    const bool bad = state->inject_fault && (tick >= 2500U) && (tick < 3000U);
    const int32_t effort = !active ? 0 : (tick < 2000U) ? 100 : (tick < 4000U) ? 300 : 600;

    /* 注入点在滤波之后，绝不调用全局Acceleration_Update/Init。 */
    Acceleration_State sample = {0};
    sample.quality = bad ? ACCELERATION_FAULT : ACCELERATION_VALID;
    sample.read_ms = tick;
    sample.filtered_mg[0] = -effort;
    sample.filtered_mg[2] = 1000;
    const Motion_Mount mount = {{MOTION_VECTOR_ONE, 0, 0}, {0, 0, 0}, true};
    const Motion_Observation motion = MotionObserver_Evaluate(&sample, &mount, NULL, tick, 30U, 0U);
    BrakeInput_Update(&state->input, active, true, tick);
    const BrakeInput_Event brake = BrakeInput_Get(&state->input, tick);
    Proportional_Step(&state->control, &state->config, &brake, active, motion.projection_valid, -motion.force_mg);
    const uint16_t request = state->control.request;

    if (request > state->peak)
    {
        state->peak = request;
    }

    state->active_steps += (request != 0U) ? 1U : 0U;
    state->fault_steps += bad ? 1U : 0U;

    if ((!active && (request != 0U)) || (request > state->config.maximum) ||
        (state->inject_fault && (tick >= 2500U) && (request != 0U)) ||
        (active && (tick >= 1010U) && (!state->inject_fault || (tick < 2500U)) && (request == 0U)))
    {
        state->failures |= 1U;
    }

    if (state->step == STEP_COUNT)
    {
        state->control = (Proportional_State){0};
        state->status = CANDIDATE_BENCH_DONE;
    }
}
