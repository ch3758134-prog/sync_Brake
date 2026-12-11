/**
 * @file motion_replay.c
 * @brief 纵向可观测性、方向、时效及正常制动会话的独立回归。
 */

#include "motion_replay.h"

#include <stddef.h>

#include "brake_session.h"
#include "event_relative.h"

static Motion_Observation Observe(int32_t force, int32_t gravity, Motion_Direction direction, uint32_t now)
{
    const Motion_Mount mount = {{MOTION_VECTOR_ONE, 0, 0}, {0, 0, 0}, true};
    Acceleration_State sample = {0};
    sample.quality = ACCELERATION_VALID;
    sample.filtered_mg[0] = force;
    sample.read_ms = now;
    const Motion_Reference reference = {gravity, 20U, now, direction, true};
    return MotionObserver_Evaluate(&sample, &mount, &reference, now, 30U, 10U);
}

static bool ProjectionCases(void)
{
    const Motion_Mount mount = {{11585, 11585, 0}, {0, 0, 0}, true};
    Acceleration_State sample = {0};
    sample.quality = ACCELERATION_VALID;
    sample.filtered_mg[0] = -212;
    sample.filtered_mg[1] = -212;
    sample.read_ms = 100U;
    Motion_Observation observation = MotionObserver_Evaluate(&sample, &mount, NULL, 100U, 30U, 10U);
    bool ok = observation.projection_valid && (observation.force_mg == -300) && !observation.estimate_valid;
    Motion_Reference reference = {100, 20U, 100U, MOTION_DIRECTION_FORWARD, true};
    observation = MotionObserver_Evaluate(&sample, &mount, &reference, 100U, 30U, 10U);
    ok = ok && observation.estimate_valid && (observation.deceleration_mg == 400) &&
         (observation.lower_mg == 369) && (observation.upper_mg == 431);
    reference.sample_ms = 70U;
    observation = MotionObserver_Evaluate(&sample, &mount, &reference, 100U, 30U, 10U);
    ok = ok && observation.projection_valid && !observation.estimate_valid;
    observation = MotionObserver_Evaluate(&sample, &mount, &reference, 130U, 30U, 10U);
    return ok && !observation.projection_valid;
}

static bool GradeCases(void)
{
    const Motion_Observation flat = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 10U);
    const Motion_Observation uphill = Observe(-200, 100, MOTION_DIRECTION_FORWARD, 10U);
    const Motion_Observation downhill = Observe(-400, -100, MOTION_DIRECTION_FORWARD, 10U);
    const Motion_Observation slope = Observe(100, 100, MOTION_DIRECTION_FORWARD, 10U);
    const Motion_Observation reverse = Observe(300, 0, MOTION_DIRECTION_REVERSE, 10U);
    const Motion_Observation stopped = Observe(100, 100, MOTION_DIRECTION_STOPPED, 10U);
    return flat.estimate_valid && uphill.estimate_valid && downhill.estimate_valid && slope.estimate_valid &&
           reverse.estimate_valid && (flat.deceleration_mg == 300) && (uphill.deceleration_mg == 300) &&
           (downhill.deceleration_mg == 300) && (slope.deceleration_mg == 0) &&
           (reverse.deceleration_mg == 300) && !stopped.estimate_valid;
}

static void Step(BrakeSession_State *session, const BrakeParameter_Value *parameter, const BrakeCurve *curve,
                 const Motion_Observation *motion, BrakeInput_Quality quality, bool active, uint32_t now)
{
    const BrakeSession_Config config = {30U, 50U};
    const BrakeParameter_Profile profile = {1U, 6U};
    const BrakeInput_Event brake = {quality, active, now};
    const System_Status system = {SYSTEM_CANDIDATE_READY, 0U, active, false};
    BrakeSession_Update(session, &config, &profile, parameter, &system, &brake, motion, curve, now);
}

static bool SessionCases(void)
{
    const BrakeParameter_Value parameter = {2U, 5U};
    static const BrakeCurve_Point points[] = {{0U, 0U}, {500U, 5000U}, {1000U, 8000U}};
    const BrakeCurve curve = {1U, {2U, 5U}, points, 3U, 100U, 50U, 20U};
    BrakeSession_State session;
    BrakeSession_Init(&session);
    Motion_Observation motion = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 10U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 10U);
    bool ok = (session.phase == BRAKE_SESSION_INHIBITED) && (session.request.request == 0U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, false, 20U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_WAITING, false, 25U);
    motion = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 30U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 30U);
    ok = ok && (session.phase == BRAKE_SESSION_ACTIVE) && (session.request.request == 1000U);
    motion = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 40U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 40U);
    ok = ok && (session.request.request == 2000U);
    motion = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 50U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 50U);
    ok = ok && (session.request.request == 3000U);
    motion = Observe(-100, 0, MOTION_DIRECTION_FORWARD, 60U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 60U);
    ok = ok && (session.request.request == 2500U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 90U);
    ok = ok && (session.phase == BRAKE_SESSION_INHIBITED) && (session.request.request == 0U);
    motion = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 100U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 100U);
    ok = ok && (session.request.request == 0U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, false, 110U);
    motion = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 120U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 120U);
    ok = ok && (session.request.request == 1000U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_WAITING, false, 121U);
    ok = ok && (session.request.request == 0U) && (session.phase == BRAKE_SESSION_INHIBITED);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, false, 130U);
    motion = Observe(300, 0, MOTION_DIRECTION_REVERSE, 140U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 140U);
    return ok && (session.request.request == 0U) && (session.phase == BRAKE_SESSION_INHIBITED);
}

static bool GateCases(void)
{
    const BrakeParameter_Value parameter = {2U, 5U};
    static const BrakeCurve_Point points[] = {{0U, 0U}, {500U, 5000U}};
    const BrakeCurve curve = {1U, {2U, 5U}, points, 2U, 100U, 50U, 20U};
    BrakeSession_State session;
    BrakeSession_Init(&session);
    Motion_Observation motion = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 0U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, false, 0U);
    motion = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 10U);
    motion.lower_mg = 200;
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 10U);
    bool ok = (session.request.request == 0U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, false, 20U);
    motion = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 30U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 30U);
    ok = ok && (session.request.request == 1000U);
    const BrakeParameter_Value changed = {2U, 6U};
    Step(&session, &changed, &curve, &motion, BRAKE_INPUT_VALID, true, 40U);
    ok = ok && (session.request.request == 0U);
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, false, 50U);
    motion = Observe(-300, 0, MOTION_DIRECTION_FORWARD, 60U);
    motion.estimate_valid = false;
    Step(&session, &parameter, &curve, &motion, BRAKE_INPUT_VALID, true, 60U);
    return ok && (session.request.request == 0U);
}

static bool RelativeCases(void)
{
    EventRelative_State state;
    EventRelative_Init(&state);
    Motion_Observation motion = Observe(100, 100, MOTION_DIRECTION_FORWARD, 0U);
    BrakeInput_Event brake = {BRAKE_INPUT_VALID, false, 0U};

    for (uint32_t now = 0U; now < 200U; now += 10U)
    {
        motion.sample_ms = now;
        brake.sample_ms = now;
        EventRelative_Update(&state, &motion, true, false, true, &brake, now);
    }

    bool ok = (state.phase == EVENT_RELATIVE_BASELINE) && (state.baseline_mg == 100);
    motion = Observe(-100, 100, MOTION_DIRECTION_FORWARD, 200U);
    brake = (BrakeInput_Event)
    {
        BRAKE_INPUT_WAITING, false, 200U
    };
    EventRelative_Update(&state, &motion, false, true, true, &brake, 200U);
    ok = ok && (state.phase == EVENT_RELATIVE_FROZEN) && !state.relative_valid;
    motion = Observe(-200, 100, MOTION_DIRECTION_FORWARD, 210U);
    brake.quality = BRAKE_INPUT_VALID;
    brake.active = true;
    brake.sample_ms = 210U;
    EventRelative_Update(&state, &motion, false, true, true, &brake, 210U);
    ok = ok && state.relative_valid && (state.relative_mg == 300);

    /* 真减速度仍300mg，但重力分量增加100mg，冻结基线候选误差-100mg。 */
    motion = Observe(-100, 200, MOTION_DIRECTION_FORWARD, 220U);
    brake.sample_ms = 220U;
    EventRelative_Update(&state, &motion, false, true, true, &brake, 220U);
    ok = ok && state.relative_valid && (state.relative_mg == 200) && (motion.deceleration_mg == 300);
    motion.sample_ms = 250U;
    brake.sample_ms = 250U;
    EventRelative_Update(&state, &motion, false, true, true, &brake, 250U);
    ok = ok && !state.relative_valid && (state.phase == EVENT_RELATIVE_REJECTED);
    motion.sample_ms = 260U;
    brake.sample_ms = 260U;
    EventRelative_Update(&state, &motion, false, true, true, &brake, 260U);
    return ok && !state.relative_valid;
}

uint32_t MotionReplay_Run(void)
{
    uint32_t failures = 0U;
    failures |= ProjectionCases() ? 0U : 1U;
    failures |= GradeCases() ? 0U : 2U;
    failures |= SessionCases() ? 0U : 4U;
    failures |= GateCases() ? 0U : 8U;
    failures |= RelativeCases() ? 0U : 16U;
    return failures;
}
