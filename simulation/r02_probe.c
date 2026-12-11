/**
 * @file r02_probe.c
 * @brief 离线研究适配器；复用现有ASW，不进入固件构建。
 */
#ifndef R02_AMALGAMATED
#include "proportional_candidate.h"
#endif

#include <stddef.h>

static BrakeInput_State brake_state;
static Proportional_State control;
static Proportional_Config settings;
static Motion_Mount mounting;

void R02_Reset(uint16_t minimum, uint16_t gain, int16_t forward_x, int16_t forward_z, int32_t bias_x)
{
    const BrakeInput_Config brake_config = {10U, 25U};
    (void)BrakeInput_Init(&brake_state, &brake_config);
    Acceleration_Init();
    control = (Proportional_State){0};
    settings = (Proportional_Config){minimum, gain, 10000U, 600U, 1000U, 20U};
    mounting = (Motion_Mount){{forward_x, 0, forward_z}, {bias_x, 0, 0}, true};
}

void R02_Step(uint32_t tick, int32_t x, int32_t z, bool active, int32_t output[4])
{
    const int32_t xyz[3] = {x, 0, z};
    Acceleration_Update(xyz, tick, false);
    const Acceleration_State sample = Acceleration_Get(tick);
    BrakeInput_Update(&brake_state, active, true, tick);
    const BrakeInput_Event brake = BrakeInput_Get(&brake_state, tick);
    const Motion_Observation motion = MotionObserver_Evaluate(&sample, &mounting, NULL, tick, 30U, 0U);
    Proportional_Step(&control, &settings, &brake, active, motion.projection_valid, -motion.force_mg);
    output[0] = control.request;
    output[1] = motion.force_mg;
    output[2] = control.minimum;
    output[3] = control.proportional;
}
