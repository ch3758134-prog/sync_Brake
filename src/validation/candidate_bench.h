/**
 * @file candidate_bench.h
 * @brief 累计LCD固件的非阻塞合成制动序列；无真实输入及执行权限。
 */
#ifndef VALIDATION_CANDIDATE_BENCH_H
#define VALIDATION_CANDIDATE_BENCH_H

#include "study_profile.h"

typedef enum
{
    CANDIDATE_BENCH_IDLE,
    CANDIDATE_BENCH_RUNNING,
    CANDIDATE_BENCH_DONE,
    CANDIDATE_BENCH_ABORTED
} CandidateBench_Status;

typedef struct
{
    CandidateBench_Status status;
    BrakeParameter_Value parameter;
    BrakeInput_State input;
    Proportional_Config config;
    Proportional_State control;
    uint32_t last_ms;
    uint16_t step;
    uint16_t peak;
    uint16_t active_steps;
    uint16_t fault_steps;
    uint16_t failures;
    bool inject_fault;
} CandidateBench_State;

/** @brief 快照参数；运行中不重启。 */
bool CandidateBench_Start(CandidateBench_State *state, BrakeParameter_Value parameter,
                          bool inject_fault, uint32_t now_ms);

/** @brief 每次最多计算一步；延迟>=50ms撤销试验请求。 */
void CandidateBench_Run(CandidateBench_State *state, uint32_t now_ms);
void CandidateBench_Cancel(CandidateBench_State *state);

#endif /* VALIDATION_CANDIDATE_BENCH_H */
