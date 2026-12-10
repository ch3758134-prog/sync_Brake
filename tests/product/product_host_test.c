/**
 * @file product_host_test.c
 * @brief LCD 独立产品纯软件合同及掉电模拟回归；不连接实际功率。
 */

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "brake_parameter.h"
#include "parameter_store.h"
#include "brake_input.h"
#include "vehicle_motion.h"
#include "system_status.h"
#include "brake_request.h"

typedef struct
{
    uint32_t slot[2][PARAMETER_STORE_WORDS];
    int32_t words_remaining;
    uint32_t erases;
    bool fail_read;
} MockFlash;

static bool MockRead(void *context, uint8_t slot, uint32_t words[PARAMETER_STORE_WORDS])
{
    const MockFlash *flash = context;

    if (flash->fail_read)
    {
        return false;
    }

    memcpy(words, flash->slot[slot], sizeof(flash->slot[slot]));
    return true;
}

static bool MockErase(void *context, uint8_t slot)
{
    MockFlash *flash = context;
    memset(flash->slot[slot], 0xFF, sizeof(flash->slot[slot]));
    ++flash->erases;
    return true;
}

static bool MockProgram(void *context, uint8_t slot, uint8_t offset, const uint32_t *words, uint8_t count)
{
    MockFlash *flash = context;

    for (uint8_t index = 0U; index < count; ++index)
    {
        if (flash->words_remaining == 0)
        {
            return false;
        }

        if (flash->words_remaining > 0)
        {
            --flash->words_remaining;
        }

        assert(flash->slot[slot][offset + index] == UINT32_MAX);
        flash->slot[slot][offset + index] = words[index];
    }

    return true;
}

static void TestStorage(void)
{
    MockFlash flash = {0};
    memset(flash.slot, 0xFF, sizeof(flash.slot));
    flash.words_remaining = -1;
    const ParameterStore_Backend backend = {&flash, MockRead, MockErase, MockProgram};
    const ParameterStore_Value initial = {11U, 2U, 5U};
    const ParameterStore_Value changed = {11U, 3U, 7U};
    ParameterStore_Value out = {0};

    assert(ParameterStore_Load(&backend, 11U, &out) == PARAMETER_STORE_EMPTY);
    assert(ParameterStore_Save(&backend, 11U, &initial, false) == PARAMETER_STORE_DENIED);
    assert(flash.erases == 0U);
    assert(ParameterStore_Save(&backend, 11U, &initial, true) == PARAMETER_STORE_OK);
    assert(ParameterStore_Save(&backend, 11U, &initial, true) == PARAMETER_STORE_OK);
    assert(flash.erases == 1U);
    const MockFlash baseline = flash;

    /* 对已有有效记录，在新记录每个字写入前断电，旧记录必须可读。 */
    for (int32_t cut = 0; cut < (int32_t)PARAMETER_STORE_WORDS; ++cut)
    {
        flash = baseline;
        flash.words_remaining = cut;
        assert(ParameterStore_Save(&backend, 11U, &changed, true) == PARAMETER_STORE_IO_ERROR);
        const ParameterStore_Result result = ParameterStore_Load(&backend, 11U, &out);
        assert((result == PARAMETER_STORE_OK) || (result == PARAMETER_STORE_RECOVERED));
        assert(out.weight_id == initial.weight_id && out.level == initial.level);
    }

    flash = baseline;
    assert(ParameterStore_Save(&backend, 11U, &changed, true) == PARAMETER_STORE_OK);
    assert(ParameterStore_Load(&backend, 11U, &out) == PARAMETER_STORE_OK);
    assert(out.weight_id == changed.weight_id && out.level == changed.level);
    assert(ParameterStore_Load(&backend, 12U, &out) == PARAMETER_STORE_INCOMPATIBLE);
    flash.slot[1][4] ^= 1U;
    assert(ParameterStore_Load(&backend, 11U, &out) == PARAMETER_STORE_RECOVERED);
    assert(out.weight_id == initial.weight_id);
    flash.fail_read = true;
    const uint32_t erases = flash.erases;
    assert(ParameterStore_Save(&backend, 11U, &changed, true) == PARAMETER_STORE_IO_ERROR);
    assert(flash.erases == erases);
    flash.fail_read = false;
    flash.slot[0][6] ^= 1U;
    assert(ParameterStore_Load(&backend, 11U, &out) == PARAMETER_STORE_CORRUPT);
    assert(ParameterStore_Save(&backend, 11U, &changed, true) == PARAMETER_STORE_CORRUPT);
    assert(flash.erases == erases);
}

static void TestInput(void)
{
    const BrakeInput_Config config = {10U, 25U};
    BrakeInput_State state;
    assert(BrakeInput_Init(&state, &config));
    BrakeInput_Update(&state, true, true, UINT32_MAX - 5U);
    assert(BrakeInput_Get(&state, UINT32_MAX - 5U).quality == BRAKE_INPUT_WAITING);
    BrakeInput_Update(&state, true, true, 4U);
    assert(BrakeInput_Get(&state, 4U).active);
    assert(BrakeInput_Get(&state, 29U).quality == BRAKE_INPUT_STALE);
    BrakeInput_Update(&state, true, true, 29U);
    assert(!BrakeInput_Get(&state, 29U).active);
    BrakeInput_Update(&state, true, true, 39U);
    assert(BrakeInput_Get(&state, 39U).active);
    BrakeInput_Update(&state, false, true, 40U);
    assert(!BrakeInput_Get(&state, 40U).active);
    BrakeInput_Update(&state, false, true, 50U);
    assert(BrakeInput_Get(&state, 50U).quality == BRAKE_INPUT_VALID);
    BrakeInput_Update(&state, true, true, 50U);
    assert(BrakeInput_Get(&state, 50U).quality == BRAKE_INPUT_FAULT);
    BrakeInput_Update(&state, true, false, 51U);
    assert(!BrakeInput_Get(&state, 51U).active);
}

static void TestBusiness(void)
{
    const BrakeParameter_Profile profile = {11U, 6U};
    BrakeParameter_Value parameter = BrakeParameter_Default();
    const BrakeParameter_Value candidate = {2U, 5U};
    assert(!BrakeParameter_IsValid(&profile, &parameter));
    assert(!BrakeParameter_Apply(&profile, &parameter, &candidate, false));
    assert(BrakeParameter_Apply(&profile, &parameter, &candidate, true));
    Acceleration_State acceleration = {0};
    acceleration.filtered_mg[0] = -300;
    acceleration.quality = ACCELERATION_VALID;
    acceleration.read_ms = 100U;
    const VehicleMotion_Mount mount = {0U, 1, 10, true};
    VehicleMotion_Reference reference = {100, 100U, true, true};
    VehicleMotion_State motion = VehicleMotion_Evaluate(&acceleration, &mount, NULL, 100U, 30U);
    assert(motion.projection_valid && !motion.trusted);
    motion = VehicleMotion_Evaluate(&acceleration, &mount, &reference, 100U, 30U);
    assert(motion.trusted && motion.deceleration_mg == 410);
    assert(!VehicleMotion_Evaluate(&acceleration, &mount, &reference, 130U, 30U).trusted);
    reference.forward_confirmed = false;
    assert(!VehicleMotion_Evaluate(&acceleration, &mount, &reference, 100U, 30U).trusted);

    System_StatusInput input = {0};
    input.initialization_complete = true;
    input.parameters_valid = true;
    input.mount_confirmed = true;
    input.motion_trusted = motion.trusted;
    input.brake.quality = BRAKE_INPUT_VALID;
    input.brake.active = true;
    System_Status system = SystemStatus_Evaluate(&input);
    assert(system.availability == SYSTEM_CANDIDATE_READY && !system.output_verified);

    /* 数值只为测试插值和变化率，不是产品标定。 */
    static const BrakeCurve_Point points[] = {{0U, 100U}, {500U, 5100U}, {1000U, 8000U}};
    BrakeCurve curve = {11U, {2U, 5U}, points, 3U, 100U, 50U, 20U};
    BrakeRequest_State request = {0};
    assert(BrakeRequest_CurveValid(&curve));
    request = BrakeRequest_Step(request, &profile, &parameter, &system, &motion, &curve, 10U);
    assert(request.active && request.request == 1000U);

    for (uint8_t index = 0U; index < 5U; ++index)
    {
        request = BrakeRequest_Step(request, &profile, &parameter, &system, &motion, &curve, 10U);
    }

    assert(request.request == 4200U);
    motion.deceleration_mg = 0;
    request = BrakeRequest_Step(request, &profile, &parameter, &system, &motion, &curve, 10U);
    assert(request.request == 3700U);
    input.faults = SYSTEM_FAULT_DISPLAY;
    system = SystemStatus_Evaluate(&input);
    assert(system.availability == SYSTEM_CANDIDATE_READY);
    input.brake.active = false;
    system = SystemStatus_Evaluate(&input);
    request = BrakeRequest_Step(request, &profile, &parameter, &system, &motion, &curve, 10U);
    assert(!request.active && request.request == 0U);
    input.brake.active = true;
    input.faults = SYSTEM_FAULT_ACCELERATION;
    system = SystemStatus_Evaluate(&input);
    assert(system.availability == SYSTEM_UNAVAILABLE);
    assert(!BrakeRequest_Step(request, &profile, &parameter, &system, &motion, &curve, 10U).active);
    input.faults = 0U;
    system = SystemStatus_Evaluate(&input);
    assert(!BrakeRequest_Step(request, &profile, &parameter, &system, &motion, &curve, 21U).active);
    curve.parameter.level = 6U;
    assert(!BrakeRequest_Step(request, &profile, &parameter, &system, &motion, &curve, 10U).active);
    assert(!BrakeRequest_Step(request, &profile, &parameter, &system, &motion, NULL, 10U).active);
}

int main(void)
{
    TestStorage();
    TestInput();
    TestBusiness();
    puts("PASS: standalone product software contracts");
    return 0;
}
