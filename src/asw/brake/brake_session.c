/**
 * @file brake_session.c
 * @brief 事件重武装、快照一致性、质量门控和逻辑请求调度。
 */

#include "brake_session.h"

#include <stddef.h>

void BrakeSession_Init(BrakeSession_State *state)
{
    if (state != NULL)
    {
        *state = (BrakeSession_State){0};
    }
}

static void Inhibit(BrakeSession_State *state)
{
    state->phase = BRAKE_SESSION_INHIBITED;
    state->request = (BrakeRequest_State){0};
    state->curve = NULL;
}

static bool Eligible(const BrakeSession_Config *config, const BrakeParameter_Profile *profile,
                     const BrakeParameter_Value *parameter, const System_Status *system,
                     const Motion_Observation *motion, const BrakeCurve *curve, uint32_t now_ms)
{
    return BrakeParameter_IsValid(profile, parameter) && BrakeRequest_CurveValid(curve) &&
           (system != NULL) && (system->availability == SYSTEM_CANDIDATE_READY) && system->brake_event &&
           ((system->faults & ~(uint32_t)SYSTEM_FAULT_DISPLAY) == 0U) &&
           (motion != NULL) && motion->projection_valid && motion->estimate_valid &&
           (motion->direction == MOTION_DIRECTION_FORWARD) && ((now_ms - motion->sample_ms) < config->max_age_ms) &&
           ((now_ms - motion->reference_ms) < config->max_age_ms) &&
           (motion->deceleration_mg >= -16000) && (motion->deceleration_mg <= 16000) &&
           (motion->lower_mg >= motion->deceleration_mg - config->max_uncertainty_mg) &&
           (motion->upper_mg <= motion->deceleration_mg + config->max_uncertainty_mg) &&
           (motion->lower_mg < motion->deceleration_mg) && (motion->upper_mg > motion->deceleration_mg) &&
           (curve->profile_id == profile->profile_id) &&
           (curve->parameter.weight_id == parameter->weight_id) && (curve->parameter.level == parameter->level);
}

void BrakeSession_Update(BrakeSession_State *state, const BrakeSession_Config *config,
                         const BrakeParameter_Profile *profile, const BrakeParameter_Value *parameter,
                         const System_Status *system, const BrakeInput_Event *brake,
                         const Motion_Observation *motion, const BrakeCurve *curve, uint32_t now_ms)
{
    if (state == NULL)
    {
        return;
    }

    if ((config == NULL) || (config->max_age_ms == 0U) || (config->max_age_ms > 1000U) ||
        (config->max_uncertainty_mg == 0U) || (config->max_uncertainty_mg > 1000U) ||
        (brake == NULL) || ((now_ms - brake->sample_ms) >= config->max_age_ms))
    {
        Inhibit(state);
        return;
    }

    if ((brake->quality == BRAKE_INPUT_VALID) && !brake->active)
    {
        BrakeSession_Init(state);
        state->phase = BRAKE_SESSION_ARMED;
        state->last_release_ms = brake->sample_ms;
        state->last_step_ms = now_ms;
        return;
    }

    /* 允许已武装的有效释放到消抖候选的短暂过渡，不允许有效事件中途掉质量。 */
    if ((brake->quality == BRAKE_INPUT_WAITING) && (state->phase == BRAKE_SESSION_ARMED) &&
        ((now_ms - state->last_release_ms) < config->max_age_ms))
    {
        return;
    }

    if ((brake->quality != BRAKE_INPUT_VALID) || !brake->active ||
        ((state->phase != BRAKE_SESSION_ARMED) && (state->phase != BRAKE_SESSION_ACTIVE)) ||
        !Eligible(config, profile, parameter, system, motion, curve, now_ms))
    {
        Inhibit(state);
        return;
    }

    if (state->phase == BRAKE_SESSION_ARMED)
    {
        if ((now_ms - state->last_release_ms) >= config->max_age_ms)
        {
            Inhibit(state);
            return;
        }

        state->phase = BRAKE_SESSION_ACTIVE;
        state->profile_id = profile->profile_id;
        state->parameter = *parameter;
        state->curve = curve;
    }
    else if ((state->profile_id != profile->profile_id) ||
             (state->parameter.weight_id != parameter->weight_id) ||
             (state->parameter.level != parameter->level) || (state->curve != curve))
    {
        Inhibit(state);
        return;
    }

    const uint32_t dt = now_ms - state->last_step_ms;

    if (dt == 0U)
    {
        return;
    }

    /* 区间供质量裁决；名义值用于隔离候选数学计算，不选择保守制动力作为实车策略。 */
    const VehicleMotion_State candidate = {motion->force_mg, motion->deceleration_mg,
                                           motion->sample_ms, true, true};
    state->request = BrakeRequest_Step(state->request, profile, parameter, system, &candidate, curve, dt);
    state->last_step_ms = now_ms;

    if (!state->request.active)
    {
        Inhibit(state);
    }
}
