/**
 * @file product_bench.c
 * @brief 复用业务模块的隔离台架集成；无实际制动功率接口。
 */

#include "product_bench.h"

#include <stddef.h>
#include <string.h>

#include "brake_parameter.h"
#include "brake_request.h"
#include "brake_curve_bench.h"
#include "mount_calibration.h"
#include "motion_observer.h"
#include "brake_cycle.h"
#include "parameter_store.h"
#include "parameter_autosave.h"
#include "validation_log.h"
#include "candidate_bench.h"

#define BENCH_PROFILE_ID UINT32_C(0x45564231)
#define BENCH_WEIGHT_COUNT (6U)
#define MOTION_MAX_AGE_MS (30U)

static const BrakeParameter_Profile profile = {BENCH_PROFILE_ID, BENCH_WEIGHT_COUNT};
static BrakeParameter_Value parameter;
static System_Status status;
static BrakeCycle_State real_cycle;
static Motion_Observation projection;
static VehicleMotion_Mount diagnostic_mount = {0U, 1, 0, true};
static uint32_t last_run_ms;
static uint32_t business_gap_max;
static uint32_t business_late;
static uint32_t business_overrun;
static void ReportCandidate(void);
static uint32_t slots[2][PARAMETER_STORE_WORDS];
static bool started;
static bool storage_fault;
static ParameterAutosave_State autosave;
static void LoadStorage(void);
static bool persistent;
static const ParameterStore_Backend *active_backend;
static MountCalibration_State calibration;
static int32_t relative_mg;
static bool relative_valid;
static CandidateBench_State candidate_bench;

/* 模拟已擦除字，只在 RAM 操作；MCU 复位后清空。 */
static bool RamRead(void *context, uint8_t slot, uint32_t words[PARAMETER_STORE_WORDS])
{
    (void)context;

    if (slot >= 2U)
    {
        return false;
    }

    memcpy(words, slots[slot], sizeof(slots[slot]));
    return true;
}

static bool RamErase(void *context, uint8_t slot)
{
    (void)context;

    if (slot >= 2U)
    {
        return false;
    }

    memset(slots[slot], 0xFF, sizeof(slots[slot]));
    return true;
}

static bool RamProgram(void *context, uint8_t slot, uint8_t offset, const uint32_t *words, uint8_t count)
{
    (void)context;

    if ((slot >= 2U) || (offset >= PARAMETER_STORE_WORDS) || (words == NULL) ||
        (count == 0U) || (count > PARAMETER_STORE_WORDS - offset))
    {
        return false;
    }

    for (uint8_t index = 0U; index < count; ++index)
    {
        if (slots[slot][offset + index] != UINT32_MAX)
        {
            return false;
        }

        slots[slot][offset + index] = words[index];
    }

    return true;
}

static const ParameterStore_Backend backend = {NULL, RamRead, RamErase, RamProgram};

bool ProductBench_Init(void)
{
    parameter = BrakeParameter_Default();
    diagnostic_mount.forward_axis = 0U;
    diagnostic_mount.forward_sign = 1;
    last_run_ms = 0U;
    business_gap_max = 0U;
    business_late = 0U;
    business_overrun = 0U;
    memset(slots, 0xFF, sizeof(slots));
    started = false;
    storage_fault = false;
    ParameterAutosave_Init(&autosave);
    persistent = false;
    active_backend = &backend;
    calibration = (MountCalibration_State){0};
    relative_valid = false;
    status = (System_Status){0};
    candidate_bench = (CandidateBench_State){0};
    projection = (Motion_Observation){0};
    Validation_Log("[PRODUCT] BENCH; BRAKE/I/V NOT CONNECTED; POWER DISABLED\r\n");
    return BrakeCycle_Init(&real_cycle);
}

void ProductBench_UseStorage(const ParameterStore_Backend *storage)
{
    persistent = true;
    active_backend = storage;

    if (storage == NULL)
    {
        storage_fault = true;
        Validation_Log("[STORE FLASH] INIT ERROR\r\n");
    }
    else
    {
        LoadStorage();
    }
}

void ProductBench_Calibrate(void)
{
    (void)MountCalibration_Start(&calibration, diagnostic_mount.forward_axis, diagnostic_mount.forward_sign);
    relative_valid = false;
    Validation_Log("[CAL] COLLECT 2S; HOLD STILL; BENCH ONLY\r\n");
}

bool ProductBench_Run(const Acceleration_State *acceleration, bool sensor_fault, bool lcd_ready, uint32_t now_ms)
{
    const CandidateBench_Status before = candidate_bench.status;
    CandidateBench_Run(&candidate_bench, now_ms);

    if (candidate_bench.status != before)
    {
        Validation_Log((candidate_bench.status == CANDIDATE_BENCH_DONE) ?
                       (candidate_bench.failures == 0U ? "[R08 SIM] DONE PASS; NO POWER\r\n" :
                        "[R08 SIM] DONE FAIL; NO POWER\r\n") : "[R08 SIM] ABORT TIMING; NO POWER\r\n");
        ReportCandidate();
    }

    const MountCalibration_Status previous_cal = calibration.status;
    MountCalibration_Update(&calibration, acceleration, now_ms);
    relative_valid = MountCalibration_Relative(&calibration, acceleration, now_ms, &relative_mg);

    if (calibration.status != previous_cal)
    {
        Validation_Log((calibration.status == MOUNT_BASELINE) ? "[CAL] BASELINE OK; RELATIVE ONLY\r\n" :
                       "[CAL] REJECTED; RETRY STATIONARY\r\n");
    }

    const uint32_t dt_ms = now_ms - last_run_ms;

    if (started && (dt_ms < BRAKE_CYCLE_PERIOD_MS))
    {
        return false;
    }

    if (started)
    {
        if (dt_ms > business_gap_max)
        {
            business_gap_max = dt_ms;
        }

        business_late += (dt_ms > BRAKE_CYCLE_PERIOD_MS) ? 1U : 0U;
        business_overrun += (dt_ms >= BRAKE_CYCLE_MAX_GAP_MS) ? 1U : 0U;
    }

    started = true;
    last_run_ms = now_ms;
    Motion_Mount mount = {0};
    mount.confirmed = true; /* 仅诊断轴映射，不代表车辆安装确认。 */
    mount.forward_q14[diagnostic_mount.forward_axis] = (int16_t)(diagnostic_mount.forward_sign * MOTION_VECTOR_ONE);
    projection = MotionObserver_Evaluate(acceleration, &mount, NULL, now_ms, MOTION_MAX_AGE_MS, 0U);

    System_StatusInput input = {0};
    input.initialization_complete = true;
    input.parameters_valid = BrakeParameter_IsValid(&profile, &parameter);
    /* 当前没有真实Brake、确认安装投影或批准标定；不借用诊断轴和试验表。 */
    BrakeCycle_Run(&real_cycle, NULL, NULL, NULL, true, now_ms);
    input.brake = real_cycle.event;

    if (sensor_fault || (acceleration == NULL) ||
        ((acceleration->quality != ACCELERATION_VALID) && (acceleration->quality != ACCELERATION_WAITING)))
    {
        input.faults |= SYSTEM_FAULT_ACCELERATION;
    }

    if (!lcd_ready)
    {
        input.faults |= SYSTEM_FAULT_DISPLAY;
    }

    if (storage_fault)
    {
        input.faults |= SYSTEM_FAULT_STORAGE;
    }

    /* 诊断轴选择不代表车辆安装已确认；无真实输入、坡度参考或量产曲线。 */
    status = SystemStatus_Evaluate(&input);
    /* 实际功率接口仍未接入；此状态只供诊断。 */
    return true;
}

LcdUi_Model ProductBench_Model(void)
{
    LcdUi_Model model = {parameter.level, 0U, LCD_UI_UNCONFIGURED, autosave.pending, storage_fault};

    if (BrakeParameter_IsValid(&profile, &parameter))
    {
        model.weight_index = (uint8_t)(parameter.weight_id - 1U);
        model.status = LCD_UI_BENCH;
    }

    if (storage_fault || ((status.faults & ~(uint32_t)SYSTEM_FAULT_DISPLAY) != 0U))
    {
        model.status = LCD_UI_FAULT;
    }

    return model;
}

bool ProductBench_Apply(const LcdUi_Request *request, uint32_t now_ms)
{
    if (request == NULL)
    {
        return false;
    }

    if (request->type == LCD_UI_REQUEST_NONE)
    {
        return true;
    }

    BrakeParameter_Value candidate = parameter;

    switch (request->type)
    {
        case LCD_UI_REQUEST_WEIGHT:
            if (request->value >= profile.weight_count)
            {
                return false;
            }

            candidate.weight_id = (uint8_t)(request->value + 1U);
            break;
        case LCD_UI_REQUEST_LEVEL:
            candidate.level = request->value;
            break;
        case LCD_UI_REQUEST_DEFAULT_LEVEL:
            candidate.level = BRAKE_LEVEL_DEFAULT;
            break;
        default:
            return false;
    }

    /* 配置许可仅限隔离功率台架；先校验候选，再调度持久化，最后更新有效 RAM。 */
    if (storage_fault || (active_backend == NULL) || ((status.faults & ~(uint32_t)SYSTEM_FAULT_DISPLAY) != 0U) ||
        !BrakeParameter_IsValid(&profile, &candidate))
    {
        return false;
    }

    if ((parameter.weight_id == candidate.weight_id) && (parameter.level == candidate.level))
    {
        return true;
    }

    const ParameterStore_Value value = {profile.profile_id, candidate.weight_id, candidate.level};
    const bool immediate = request->type != LCD_UI_REQUEST_LEVEL;

    if (!ParameterAutosave_Queue(&autosave, &value, now_ms, immediate))
    {
        return false;
    }

    parameter = candidate;
    return true;
}

bool ProductBench_StorageDue(uint32_t now_ms)
{
    return !storage_fault && autosave.pending && ((now_ms - autosave.since_ms) >= autosave.delay_ms);
}

void ProductBench_RunStorage(uint32_t now_ms, bool maintenance_allowed)
{
    if (storage_fault || !autosave.pending)
    {
        return;
    }

    const ParameterAutosave_Result result = ParameterAutosave_Run(&autosave, active_backend, now_ms,
                                                                   maintenance_allowed);

    if (result == PARAMETER_AUTOSAVE_SAVED)
    {
        Validation_Log(persistent ? "[STORE FLASH] AUTO SAVE OK\r\n" : "[STORE RAM] AUTO SAVE OK\r\n");
    }
    else if (result == PARAMETER_AUTOSAVE_RETRY)
    {
        Validation_Log("[STORE] AUTO SAVE RETRY\r\n");
    }
    else if (result == PARAMETER_AUTOSAVE_FAULT)
    {
        storage_fault = true;
        Validation_Log("[STORE] AUTO SAVE ERROR\r\n");
    }
}

static void LoadStorage(void)
{
    ParameterStore_Value value;
    const ParameterStore_Result result = ParameterStore_Load(active_backend, profile.profile_id, &value);
    BrakeParameter_Value candidate = BrakeParameter_Default();
    bool valid = result == PARAMETER_STORE_EMPTY;

    if ((result == PARAMETER_STORE_OK) || (result == PARAMETER_STORE_RECOVERED))
    {
        candidate.weight_id = value.weight_id;
        candidate.level = value.level;
        valid = BrakeParameter_IsValid(&profile, &candidate);
    }

    if (valid)
    {
        parameter = candidate;
    }

    ParameterAutosave_Init(&autosave);
    storage_fault = !valid;
    if (persistent)
    {
        Validation_Log(!valid ? "[STORE FLASH] LOAD ERROR\r\n" :
                       (result == PARAMETER_STORE_EMPTY) ? "[STORE FLASH] EMPTY\r\n" :
                       (result == PARAMETER_STORE_RECOVERED) ? "[STORE FLASH] RECOVERED\r\n" :
                       "[STORE FLASH] LOAD OK\r\n");
    }
    else
    {
        Validation_Log(!valid ? "[STORE RAM] LOAD ERROR\r\n" :
                       (result == PARAMETER_STORE_EMPTY) ? "[STORE RAM] EMPTY\r\n" : "[STORE RAM] LOAD OK\r\n");
    }
}

void ProductBench_SelectAxis(uint8_t axis, int8_t sign)
{
    if ((axis < 3U) && ((sign == 1) || (sign == -1)))
    {
        diagnostic_mount.forward_axis = axis;
        diagnostic_mount.forward_sign = sign;
        projection = (Motion_Observation){0};
        calibration = (MountCalibration_State){0};
        relative_valid = false;
    }
}

static void Decimal(char *field, uint32_t value, uint8_t width)
{
    while (width != 0U)
    {
        --width;
        field[width] = (char)('0' + value % 10U);
        value /= 10U;
    }
}

void ProductBench_StartCandidate(bool fault, uint32_t now_ms)
{
    if (candidate_bench.status == CANDIDATE_BENCH_RUNNING)
    {
        Validation_Log("[R08 SIM] START DENIED; BUSY\r\n");
        return;
    }

    if (storage_fault)
    {
        Validation_Log("[R08 SIM] START DENIED; STORAGE FAULT\r\n");
        return;
    }

    if (!CandidateBench_Start(&candidate_bench, parameter, fault, now_ms))
    {
        Validation_Log("[R08 SIM] START DENIED; CONFIGURE WEIGHT\r\n");
        return;
    }

    Validation_Log(fault ? "[R08 SIM] START FAULT; SNAPSHOT; NO POWER\r\n" :
                   "[R08 SIM] START NORMAL; SNAPSHOT; NO POWER\r\n");
}

void ProductBench_CancelCandidate(void)
{
    if (candidate_bench.status != CANDIDATE_BENCH_RUNNING)
    {
        Validation_Log("[R08 SIM] CANCEL IGNORED; NOT RUNNING\r\n");
        return;
    }

    CandidateBench_Cancel(&candidate_bench);
    Validation_Log("[R08 SIM] CANCELLED; NO POWER\r\n");
    ReportCandidate();
}

static void ReportCandidate(void)
{
    if (candidate_bench.status == CANDIDATE_BENCH_IDLE)
    {
        return;
    }

    char line[] = "[R08 SIM] S=0 W=0 L=00 STEP=000 REQ=00000 PEAK=00000 ON=000 FAULT=000 FAIL=0\r\n";
    line[12] = (char)('0' + (uint8_t)candidate_bench.status);
    line[16] = (char)('0' + candidate_bench.parameter.weight_id);
    Decimal(&line[20], candidate_bench.parameter.level, 2U);
    Decimal(&line[28], candidate_bench.step, 3U);
    Decimal(&line[36], candidate_bench.cycle.control.request, 5U);
    Decimal(&line[47], candidate_bench.peak, 5U);
    Decimal(&line[56], candidate_bench.active_steps, 3U);
    Decimal(&line[66], candidate_bench.fault_steps, 3U);
    line[75] = (char)('0' + candidate_bench.failures);
    Validation_Log(line);
}

void ProductBench_Report(void)
{
    if (candidate_bench.status == CANDIDATE_BENCH_RUNNING)
    {
        ReportCandidate();
    }

    char line[] = "[PRODUCT] W=0 L=00 STATE=0 F=00 REQ=00000 AX=+X PROJ=------ BRK/I/V=NA\r\n";
    line[12] = (char)('0' + parameter.weight_id);
    Decimal(&line[16], parameter.level, 2U);
    line[25] = (char)('0' + (uint8_t)status.availability);
    Decimal(&line[29], status.faults, 2U);
    Decimal(&line[36], real_cycle.control.request, 5U);
    line[45] = (diagnostic_mount.forward_sign == 1) ? '+' : '-';
    line[46] = "XYZ"[diagnostic_mount.forward_axis];

    if (projection.projection_valid)
    {
        const int32_t value = projection.force_mg;
        line[53] = (value < 0) ? '-' : '+';
        Decimal(&line[54], (uint32_t)((value < 0) ? -value : value), 5U);
    }

    char cal[] = "[CAL] STATE=0 BASE=------ REL=------ UNTRUSTED\r\n";
    cal[12] = (char)('0' + (uint8_t)calibration.status);

    if (calibration.status == MOUNT_BASELINE)
    {
        const int32_t base = calibration.baseline_mg;
        cal[19] = (base < 0) ? '-' : '+';
        Decimal(&cal[20], (uint32_t)((base < 0) ? -base : base), 5U);
    }

    if (relative_valid)
    {
        cal[30] = (relative_mg < 0) ? '-' : '+';
        Decimal(&cal[31], (uint32_t)((relative_mg < 0) ? -relative_mg : relative_mg), 5U);
    }

    char timing[] = "[R09 TIME] gapMax=00000ms late=00000 overrun=00000\r\n";
    Decimal(&timing[18], (business_gap_max > 99999U) ? 99999U : business_gap_max, 5U);
    Decimal(&timing[31], (business_late > 99999U) ? 99999U : business_late, 5U);
    Decimal(&timing[45], (business_overrun > 99999U) ? 99999U : business_overrun, 5U);
    Validation_Log(timing);
    business_gap_max = 0U;
    business_late = 0U;
    business_overrun = 0U;
    Validation_Log(cal);
    Validation_Log("[MOTION] DIR=UNKNOWN REF=NONE; NO VERIFIED DECEL\r\n");
    Validation_Log(storage_fault ? "[NVM] FAULT\r\n" : autosave.pending ? "[NVM] PENDING\r\n" : "[NVM] IDLE\r\n");
    Validation_Log(line);
}

void ProductBench_TestCurves(void)
{
    bool valid = true;
    BrakeCurve_Point points[BENCH_CURVE_POINTS];
    BrakeCurve curve;

    for (uint8_t weight = 1U; weight <= profile.weight_count; ++weight)
    {
        for (uint8_t level = 1U; level <= 10U; ++level)
        {
            const BrakeParameter_Value value = {weight, level};
            valid = valid && BrakeCurveBench_Build(&profile, &value, points, &curve);
        }
    }

    Validation_Log(valid ? "[SIM CURVES] 60 VALID; SYNTHETIC ONLY\r\n" : "[SIM CURVES] FAIL\r\n");

    if (valid && BrakeCurveBench_Build(&profile, &parameter, points, &curve))
    {
        char line[] = "[SIM CURVE] W=0 L=00 R250=00000 R500=00000 R1000=00000\r\n";
        line[14] = (char)('0' + parameter.weight_id);
        Decimal(&line[18], parameter.level, 2U);
        Decimal(&line[26], points[1].request, 5U);
        Decimal(&line[37], points[2].request, 5U);
        Decimal(&line[49], points[3].request, 5U);
        Validation_Log(line);
    }
}

/* 固定数学用例只使用局部状态；不向真实产品路径注入 Brake 或传感器数据。 */
void ProductBench_TestScenario(void)
{
    BrakeInput_State simulated;
    const BrakeInput_Config input_config = {10U, 25U};
    const BrakeParameter_Value simulated_parameter = {2U, 5U};
    const VehicleMotion_Mount mount = {0U, 1, 0, true};
    const VehicleMotion_Reference reference = {100, 20U, true, true};
    static const BrakeCurve_Point points[] = {{0U, 100U}, {500U, 5100U}, {1000U, 8000U}};
    const BrakeCurve curve = {BENCH_PROFILE_ID, {2U, 5U}, points, 3U, 100U, 50U, 20U};
    Acceleration_State acceleration = {0};
    acceleration.quality = ACCELERATION_VALID;
    acceleration.filtered_mg[0] = -300;
    acceleration.read_ms = 20U;

    if (!BrakeInput_Init(&simulated, &input_config))
    {
        Validation_Log("[SIM ONLY] INIT FAIL\r\n");
        return;
    }

    BrakeInput_Update(&simulated, true, true, 10U);
    BrakeInput_Update(&simulated, true, true, 20U);
    const VehicleMotion_State motion = VehicleMotion_Evaluate(&acceleration, &mount, &reference, 20U, 30U);
    System_StatusInput input = {0};
    input.initialization_complete = true;
    input.parameters_valid = true;
    input.mount_confirmed = true;
    input.motion_trusted = motion.trusted;
    input.brake = BrakeInput_Get(&simulated, 20U);
    System_Status sim_status = SystemStatus_Evaluate(&input);
    BrakeRequest_State sim = {0};
    sim = BrakeRequest_Step(sim, &profile, &simulated_parameter, &sim_status, &motion, &curve, 10U);
    const bool rising = sim.active && (sim.request == 1000U) && (motion.deceleration_mg == 400);

    BrakeInput_Update(&simulated, false, true, 21U);
    input.brake = BrakeInput_Get(&simulated, 21U);
    sim_status = SystemStatus_Evaluate(&input);
    sim = BrakeRequest_Step(sim, &profile, &simulated_parameter, &sim_status, &motion, &curve, 1U);
    const bool released = !sim.active && (sim.request == 0U);

    input.brake = BrakeInput_Get(&simulated, 50U);
    sim_status = SystemStatus_Evaluate(&input);
    const bool stale = (input.brake.quality == BRAKE_INPUT_STALE) &&
                       (sim_status.availability == SYSTEM_INPUT_UNAVAILABLE);
    Validation_Log((rising && released && stale) ?
                   "[SIM ONLY] PASS DEC=400 REQ=1000 RELEASE=0 STALE=1\r\n" :
                   "[SIM ONLY] FAIL; NO POWER\r\n");
}
