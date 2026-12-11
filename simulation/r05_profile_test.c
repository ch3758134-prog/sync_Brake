/**
 * @file r05_profile_test.c
 * @brief 离线标定合同及现有候选故障行为测试；不进入固件构建。
 */
#include "proportional_candidate.h"

#include <assert.h>
#include <stdio.h>

#define WEIGHTS (6U)
#define LEVELS (10U)
#define LIMIT (10000U)
#define FIXTURE_ID (0x52303501U)

typedef struct
{
    uint32_t id;
    Proportional_Config entries[WEIGHTS][LEVELS];
} StudyProfile;

static bool Valid(const StudyProfile *p)
{
    if ((p == NULL) || (p->id != FIXTURE_ID))
    {
        return false;
    }

    for (unsigned w = 0; w < WEIGHTS; ++w)
    {
        for (unsigned l = 0; l < LEVELS; ++l)
        {
            const Proportional_Config *c = &p->entries[w][l];

            if ((c->minimum > c->maximum) || (c->maximum > LIMIT) ||
                (c->rise_per_step == 0U) || (c->rise_per_step > LIMIT) ||
                (c->fall_per_step == 0U) || (c->fall_per_step > LIMIT) || (c->deadband_mg > 2000U))
            {
                return false;
            }

            /* 这是线性候选的充分单调条件；不要求不同重量档之间逐点排序。 */
            if (l > 0U)
            {
                const Proportional_Config *previous = &p->entries[w][l - 1U];

                if ((c->minimum < previous->minimum) || (c->gain_per_g < previous->gain_per_g) ||
                    (c->maximum < previous->maximum) || (c->deadband_mg > previous->deadband_mg))
                {
                    return false;
                }
            }
        }
    }

    return true;
}

static bool Resolve(const StudyProfile *p, uint32_t id, BrakeParameter_Value value, Proportional_Config *out)
{
    const BrakeParameter_Profile contract = {id, WEIGHTS};

    if ((out == NULL) || !Valid(p) || (p->id != id) || !BrakeParameter_IsValid(&contract, &value))
    {
        return false;
    }

    *out = p->entries[value.weight_id - 1U][value.level - 1U];
    return true;
}

static StudyProfile Fixture(void)
{
    StudyProfile p = {0};
    p.id = FIXTURE_ID;

    /* 合成测试数据刻意独立变化；不提供实车标定或执行许可。 */
    for (unsigned w = 0; w < WEIGHTS; ++w)
    {
        for (unsigned l = 0; l < LEVELS; ++l)
        {
            const Proportional_Config c =
            {
                (uint16_t)(100U + w * 30U), (uint16_t)(1000U + w * 80U + l * 170U),
                (uint16_t)(2500U + l * 300U), 500U, 900U, 25U
            };
            p.entries[w][l] = c;
        }
    }

    return p;
}

static unsigned CurveCases(const StudyProfile *p)
{
    unsigned count = 0U;
    const BrakeInput_Event released = {BRAKE_INPUT_VALID, false, 0U};
    const BrakeInput_Event active = {BRAKE_INPUT_VALID, true, 10U};

    for (unsigned w = 1; w <= WEIGHTS; ++w)
    {
        for (int32_t effort = -200; effort <= 2000; effort += 10)
        {
            uint16_t previous = 0U;

            for (unsigned l = 1; l <= LEVELS; ++l)
            {
                const BrakeParameter_Value v = {(uint8_t)w, (uint8_t)l};
                Proportional_Config c;
                assert(Resolve(p, FIXTURE_ID, v, &c));
                Proportional_State s = {0};
                Proportional_Step(&s, &c, &released, false, true, effort);

                for (unsigned step = 0; step < 32U; ++step)
                {
                    const uint16_t old = s.request;
                    Proportional_Step(&s, &c, &active, true, true, effort);
                    assert(s.request <= c.maximum);
                    assert((uint32_t)s.request <= (uint32_t)old + c.rise_per_step);
                }

                assert(s.request == s.target && s.request >= previous);
                previous = s.request;
                const uint16_t old = s.request;
                Proportional_Step(&s, &c, &active, true, true, 0);
                assert((uint32_t)old <= (uint32_t)s.request + c.fall_per_step);
                Proportional_Step(&s, &c, &released, false, true, effort);
                assert(s.request == 0U);
                ++count;
            }
        }
    }

    return count;
}

static void InvalidCases(const StudyProfile *p)
{
    Proportional_Config out = {123U, 0U, 0U, 0U, 0U, 0U};
    const BrakeParameter_Value v = {1U, 1U};
    const BrakeParameter_Value unset = {0U, 5U};
    const BrakeParameter_Value bad_level = {1U, 11U};
    assert(!Resolve(p, 0U, v, &out));
    assert(!Resolve(p, FIXTURE_ID, unset, &out));
    assert(!Resolve(p, FIXTURE_ID, bad_level, &out));
    assert(!Resolve(p, FIXTURE_ID, v, NULL));
    StudyProfile bad = *p;
    bad.entries[0][0].maximum = 0U;
    assert(!Resolve(&bad, FIXTURE_ID, v, &out));
    bad = *p;
    bad.entries[0][1].gain_per_g = 0U;
    assert(!Resolve(&bad, FIXTURE_ID, v, &out));
    bad = *p;
    bad.entries[5][9].rise_per_step = 0U;
    assert(!Resolve(&bad, FIXTURE_ID, v, &out));
    assert(out.minimum == 123U);
}

static void Tick(BrakeInput_State *input, Proportional_State *s, const Proportional_Config *c,
                 uint32_t now, bool active, bool electrical, bool sensor)
{
    BrakeInput_Update(input, active, electrical, now);
    const BrakeInput_Event event = BrakeInput_Get(input, now);
    Proportional_Step(s, c, &event, active, sensor, 300);
}

static void FaultCases(const StudyProfile *p)
{
    const Proportional_Config *c = &p->entries[2][4];
    const BrakeInput_Config timing = {10U, 25U};
    BrakeInput_State input;
    Proportional_State s = {0};
    assert(BrakeInput_Init(&input, &timing));
    Tick(&input, &s, c, 10U, true, true, true);
    Tick(&input, &s, c, 20U, true, true, true);
    assert(s.request == 0U && s.phase == 3U);
    Tick(&input, &s, c, 30U, false, true, true);
    Tick(&input, &s, c, 40U, false, true, true);
    Tick(&input, &s, c, 50U, true, true, true);
    Tick(&input, &s, c, 60U, true, true, true);
    assert(s.request > 0U);
    Tick(&input, &s, c, 70U, true, true, false);
    assert(s.request == 0U && s.phase == 3U);
    Tick(&input, &s, c, 80U, true, true, true);
    assert(s.request == 0U && s.phase == 3U);
    Tick(&input, &s, c, 90U, false, true, true);
    Tick(&input, &s, c, 100U, false, true, true);
    Tick(&input, &s, c, 110U, true, true, true);
    Tick(&input, &s, c, 120U, true, true, true);
    assert(s.request > 0U);
    const BrakeInput_Event stale = BrakeInput_Get(&input, 145U);
    assert(stale.quality == BRAKE_INPUT_STALE);
    Proportional_Step(&s, c, &stale, true, true, 300);
    assert(s.request == 0U && s.phase == 3U);
    Tick(&input, &s, c, 150U, false, true, true);
    Tick(&input, &s, c, 160U, false, true, true);
    Tick(&input, &s, c, 170U, true, true, true);
    Tick(&input, &s, c, 180U, true, true, true);
    assert(s.request > 0U);
    Tick(&input, &s, c, 190U, true, false, true);
    assert(s.request == 0U && s.phase == 3U);
    Tick(&input, &s, c, 200U, true, true, true);
    Tick(&input, &s, c, 210U, true, true, true);
    assert(s.request == 0U && s.phase == 3U);
}

int main(void)
{
    const StudyProfile p = Fixture();
    assert(Valid(&p));
    InvalidCases(&p);
    const unsigned count = CurveCases(&p);
    FaultCases(&p);
    printf("PASS: %u profile/effort cases, invalid profiles and current candidate fault sequence\n", count);
    return 0;
}
