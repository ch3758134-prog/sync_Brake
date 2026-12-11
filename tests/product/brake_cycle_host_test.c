/**
 * @file brake_cycle_host_test.c
 * @brief 共用候选周期：独立实例、参数快照、新鲜度及时间约束。
 */
#include "brake_cycle.h"

#include <assert.h>
#include <stdio.h>

static const Proportional_Config low = {100U, 1000U, 3000U, 500U, 900U, 25U};
static const Proportional_Config high = {100U, 2000U, 5000U, 500U, 900U, 25U};

static void Tick(BrakeCycle_State *state, uint32_t now, bool active, const Proportional_Config *config)
{
    const BrakeCycle_Input raw = {active, true, now};
    Motion_Observation motion = {0};
    motion.sample_ms = now;
    motion.projection_valid = true;
    motion.force_mg = -300;
    BrakeCycle_Run(state, &raw, &motion, config, false, now);
}

int main(void)
{
    BrakeCycle_State state;
    BrakeCycle_State absent;
    assert(BrakeCycle_Init(&state));
    assert(BrakeCycle_Init(&absent));
    Tick(&state, 10U, true, &low);
    Tick(&state, 20U, true, &low);
    assert(state.control.request == 0U);
    Tick(&state, 30U, false, &low);
    Tick(&state, 40U, false, &low);
    Tick(&state, 50U, true, &low);
    Tick(&state, 60U, true, &high);
    assert(state.control.request == 375U);
    BrakeCycle_Run(&absent, NULL, NULL, NULL, true, 60U);
    assert(absent.control.request == 0U && state.control.request == 375U);
    Tick(&state, 70U, true, &high);
    assert(state.control.request == 375U);
    Tick(&state, 80U, false, &high);
    assert(state.control.request == 0U);
    Tick(&state, 90U, false, &high);
    Tick(&state, 100U, true, &high);
    Tick(&state, 110U, true, &high);
    Tick(&state, 120U, true, &high);
    assert(state.control.request == 650U);
    Tick(&state, 145U, true, &high);
    assert(state.control.request == 0U && !state.snapshot_valid);
    Tick(&state, 155U, true, &high);
    Tick(&state, 165U, true, &high);
    assert(state.control.request == 0U);
    Tick(&state, 175U, false, &high);
    Tick(&state, 185U, false, &high);
    Tick(&state, 195U, true, &high);
    Tick(&state, 205U, true, &high);
    assert(state.control.request > 0U);

    const BrakeCycle_Input stale = {true, true, 180U};
    Motion_Observation motion = {0};
    motion.sample_ms = 215U;
    motion.projection_valid = true;
    motion.force_mg = -300;
    BrakeCycle_Run(&state, &stale, &motion, &high, false, 215U);
    assert(state.control.request == 0U);
    assert(BrakeCycle_Init(&state));
    Tick(&state, UINT32_MAX - 19U, false, &low);
    Tick(&state, UINT32_MAX - 9U, false, &low);
    Tick(&state, 0U, true, &low);
    Tick(&state, 10U, true, &low);
    assert(state.control.request == 375U);
    const BrakeCycle_Input raw = {true, true, 20U};
    motion.sample_ms = UINT32_MAX - 9U;
    BrakeCycle_Run(&state, &raw, &motion, &low, false, 20U);
    assert(state.control.request == 0U);
    puts("PASS: shared brake candidate cycle");
    return 0;
}
