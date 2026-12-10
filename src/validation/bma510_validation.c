/**
 * @file bma510_validation.c
 * @brief 首轮三轴原始数据、采样新鲜度及通信诊断；不实现制动算法。
 */

#include "bma510_validation.h"

#include "acceleration.h"
#include "board_cfg.h"
#include "timebase.h"
#include "validation_log.h"

#define POLL_MS        (2U)
#define REPORT_MS      (1000U)
#define HEALTH_MS      (1000U)
#define STALE_MS       (100U)
#define RAW_LIMIT      (32760)

static bool initialized;
static bool have_sample;
static bool fault_reported;
static uint32_t last_poll;
static uint32_t last_report;
static uint32_t last_health;
static uint32_t last_valid;
static uint16_t observed;
static bool seen_valid;
static uint32_t max_read_ms;
static uint32_t max_gap_ms;
static uint32_t max_health_ms;
static Bma510_Sample latest;
static Bma510Validation_State state = BMA510_VALIDATION_WAITING;

/* 数字格式固定，不使用浮点 printf。 */
static void FormatUnsigned(char *out, uint32_t value, uint8_t width)
{
    while (width > 0U)
    {
        --width;
        out[width] = (char)('0' + value % 10U);
        value /= 10U;
    }
}

static void FormatSigned(char *out, int32_t value)
{
    out[0] = (value < 0) ? '-' : '+';
    const uint32_t magnitude = (uint32_t)((value < 0) ? -value : value);
    FormatUnsigned(&out[1], magnitude, 5U);
}

static int32_t ToMg(int16_t raw, uint8_t range_g)
{
    /* 16位补码，满量程 range_g 对应 32768 LSB；整数截断误差小于1 mg。 */
    return (int32_t)raw * (int32_t)range_g * 1000 / 32768;
}

/* 一秒窗口实测统计；毫秒时基分辨率为1ms，不代表精确总线波形。 */
static uint32_t LimitField(uint32_t value)
{
    return (value > 99999U) ? 99999U : value;
}

static void Report(uint32_t elapsed_ms)
{
    char line[] = "[ACC] raw X=+00000 Y=+00000 Z=+00000 mg X=+00000 Y=+00000 Z=+00000 N=0000\r\n";
    FormatSigned(&line[12], latest.x);
    FormatSigned(&line[21], latest.y);
    FormatSigned(&line[30], latest.z);
    FormatSigned(&line[42], ToMg(latest.x, latest.range_g));
    FormatSigned(&line[51], ToMg(latest.y, latest.range_g));
    FormatSigned(&line[60], ToMg(latest.z, latest.range_g));
    FormatUnsigned(&line[69], observed, 4U);
    char timing[] = "[ACC TIME] dt=00000ms Hz=0000 readMax=00000ms gapMax=00000ms healthMax=00000ms\r\n";
    const uint32_t rate = ((uint32_t)observed * 1000U + elapsed_ms / 2U) / elapsed_ms;
    FormatUnsigned(&timing[14], LimitField(elapsed_ms), 5U);
    FormatUnsigned(&timing[25], (rate > 9999U) ? 9999U : rate, 4U);
    FormatUnsigned(&timing[38], LimitField(max_read_ms), 5U);
    FormatUnsigned(&timing[53], LimitField(max_gap_ms), 5U);
    FormatUnsigned(&timing[71], LimitField(max_health_ms), 5U);

    Validation_Log(line);
    Validation_Log(timing);
    const Acceleration_State signal = Acceleration_Get(Timebase_NowMs());

    if (signal.quality == ACCELERATION_VALID)
    {
        char filtered[] = "[ASW] LPF MG X=+00000 Y=+00000 Z=+00000 ";
        FormatSigned(&filtered[15], signal.filtered_mg[0]);
        FormatSigned(&filtered[24], signal.filtered_mg[1]);
        FormatSigned(&filtered[33], signal.filtered_mg[2]);
        Validation_Log(filtered);
        Validation_Log(signal.stable ? "STABLE\r\n" : "UNSTABLE\r\n");
    }
}

/* 失败后只打印保存的诊断信息，不重新访问故障总线。 */
static void ReportDiagnostic(void)
{
    static const char hex[] = "0123456789ABCDEF";
    const Bma510_Diagnostic diagnostic = Bma510_GetDiagnostic();
    char line[] = "[BMA510] stage=00 reg=0x00 op=R phase=0\r\n";
    FormatUnsigned(&line[15], (uint32_t)diagnostic.stage, 2U);
    line[24] = hex[diagnostic.reg >> 4U];
    line[25] = hex[diagnostic.reg & 0x0FU];
    line[30] = diagnostic.write ? 'W' : 'R';
    FormatUnsigned(&line[38], (uint32_t)diagnostic.phase, 1U);
    Validation_Log(line);
}

static void ReportError(const char *stage, Bma510_Result result)
{
    char code[] = " result=00 bus=00\r\n";
    FormatUnsigned(&code[8], (uint32_t)result, 2U);
    FormatUnsigned(&code[15], (uint32_t)Bma510_LastBusResult(), 2U);
    Validation_Log(stage);
    Validation_Log(code);
    ReportDiagnostic();
}

/* 传输或配置失败后驱动可能已释放 I2C；保留故障，等待排障后 MCU 复位。 */
static void StopAcquisition(const char *stage, Bma510_Result result)
{
    Acceleration_Invalidate(ACCELERATION_FAULT);
    initialized = false;
    have_sample = false;
    state = BMA510_VALIDATION_FAULT;
    ReportError(stage, result);
}

static void FormatHex32(char *out, uint32_t value)
{
    static const char hex[] = "0123456789ABCDEF";

    for (uint8_t index = 0U; index < 8U; ++index)
    {
        out[7U - index] = hex[value & 0x0FU];
        value >>= 4U;
    }
}

/* 初始化回读使用十六进制；FF表示该项未采集。 */
static void ReportI2cInit(void)
{
    const I2c_InitDiagnostic info = I2c_LastInitDiagnostic();
    static const char hex[] = "0123456789ABCDEF";
    const uint8_t values[] =
    {
        info.stage, info.scl_mux, info.sda_mux, info.input_enabled,
        info.output_enabled, info.output_latch, info.initial_levels,
        info.settled_levels, info.weak_pull_levels, info.restored_levels
    };
    static const uint8_t offsets[] = {11U, 18U, 21U, 27U, 33U, 40U, 49U, 52U, 60U, 71U};
    char line[] = "[I2C] init=00 mux=00/00 in=00 oe=00 out=00 level=00/00 weak=00 restore=00\r\n";

    for (uint8_t index = 0U; index < sizeof(values); ++index)
    {
        line[offsets[index]] = hex[values[index] >> 4U];
        line[offsets[index] + 1U] = hex[values[index] & 0x0FU];
    }

    Validation_Log(line);

    if (!Board_I2cConfig.software_mode)
    {
        char hardware[] = "[I2C HW] sdk=0x00000000 MSTS=0x00000000 baud=0x00000000 irq=00\r\n";
        FormatHex32(&hardware[15], info.sdk_status);
        FormatHex32(&hardware[31], info.master_status);
        FormatHex32(&hardware[47], info.actual_baud_hz);
        hardware[60] = hex[info.actual_irq_priority >> 4U];
        hardware[61] = hex[info.actual_irq_priority & 0x0FU];
        Validation_Log(hardware);
    }
}

void Bma510Validation_Init(void)
{
    Acceleration_Init();
    if (Board_I2cConfig.software_mode)
    {
        Validation_Log("[BMA510] GPIO I2C PTD1/PTD0 ADDR=0x18\r\n");
    }
    else
    {
        Validation_Log("[BMA510] I2C1 100kHz ADDR=0x18\r\n");
    }

    uint8_t pulses;
    const I2c_Result recovery = I2c_RecoverBus(&Board_I2cConfig, &pulses);
    char recovery_line[] = "[I2C RECOVER] result=00 pulses=00\r\n";
    FormatUnsigned(&recovery_line[21], (uint32_t)recovery, 2U);
    FormatUnsigned(&recovery_line[31], pulses, 2U);
    Validation_Log(recovery_line);

    if (recovery != I2C_RESULT_OK)
    {
        Acceleration_Invalidate(ACCELERATION_FAULT);
        state = BMA510_VALIDATION_FAULT;
        Validation_Log("[BMA510] BUS RECOVERY ERROR\r\n");
        return;
    }

    Validation_Log(Board_Bma510Config.reset_via_gpio ?
                   "[BMA510] STARTUP GPIO SOFT RESET; THEN RUN BUS\r\n" :
                   "[BMA510] STARTUP SOFT RESET\r\n");

    const Bma510_Result result = Bma510_Init(&Board_Bma510Config);

    if (result != BMA510_RESULT_OK)
    {
        StopAcquisition("[BMA510] INIT ERROR", result);
        ReportI2cInit();
        return;
    }

    const Bma510_Diagnostic reset = Bma510_GetDiagnostic();
    char reset_line[] = "[BMA510] RESET VERIFIED bus=00\r\n";
    FormatUnsigned(&reset_line[28], (uint32_t)reset.reset_bus_result, 2U);
    Validation_Log(reset_line);
    initialized = true;
    const uint32_t now = Timebase_NowMs();
    last_poll = now;
    last_report = now;
    last_health = now;
    last_valid = now;
    Validation_Log("[BMA510] INIT OK ID=0xC0 HEALTH_MASK=0x0F ODR=100Hz RANGE=2g\r\n");
}

Bma510Validation_State Bma510Validation_Run(void)
{
    if (!initialized)
    {
        return state;
    }

    if (Timebase_Elapsed(last_health, HEALTH_MS))
    {
        last_health = Timebase_NowMs();
        const Bma510_Result result = Bma510_CheckHealth();
        const uint32_t health_ms = Timebase_NowMs() - last_health;

        if (health_ms > max_health_ms)
        {
            max_health_ms = health_ms;
        }

        if (result != BMA510_RESULT_OK)
        {
            StopAcquisition("[BMA510] HEALTH ERROR", result);
            return state;
        }
    }

    if (Timebase_Elapsed(last_poll, POLL_MS))
    {
        last_poll = Timebase_NowMs();
        const Bma510_Result result = Bma510_ReadRaw(&latest);
        const uint32_t read_ms = Timebase_NowMs() - last_poll;

        if (read_ms > max_read_ms)
        {
            max_read_ms = read_ms;
        }

        if (result == BMA510_RESULT_OK)
        {
            if (seen_valid)
            {
                const uint32_t gap_ms = latest.read_ms - last_valid;

                if (gap_ms > max_gap_ms)
                {
                    max_gap_ms = gap_ms;
                }
            }

            seen_valid = true;
            last_valid = latest.read_ms;
            const int32_t xyz_mg[3] =
            {
                ToMg(latest.x, latest.range_g),
                ToMg(latest.y, latest.range_g),
                ToMg(latest.z, latest.range_g)
            };
            const bool at_limit = (latest.x >= RAW_LIMIT) || (latest.x <= -RAW_LIMIT) ||
                                  (latest.y >= RAW_LIMIT) || (latest.y <= -RAW_LIMIT) ||
                                  (latest.z >= RAW_LIMIT) || (latest.z <= -RAW_LIMIT);
            Acceleration_Update(xyz_mg, latest.read_ms, at_limit);
            have_sample = true;
            state = (Acceleration_Get(latest.read_ms).quality == ACCELERATION_VALID) ?
                    BMA510_VALIDATION_VALID : BMA510_VALIDATION_FAULT;

            if (observed < 9999U)
            {
                ++observed;
            }

            if (fault_reported)
            {
                Validation_Log("[BMA510] DATA RECOVERED\r\n");
                fault_reported = false;
            }
        }
        else if (result == BMA510_RESULT_INVALID_DATA)
        {
            Acceleration_Invalidate(ACCELERATION_FAULT);
            have_sample = false;
            state = BMA510_VALIDATION_FAULT;

            if (!fault_reported)
            {
                ReportError("[BMA510] INVALID DATA", result);
                fault_reported = true;
            }
        }
        else if (result != BMA510_RESULT_NO_DATA)
        {
            StopAcquisition("[BMA510] READ ERROR", result);
            return state;
        }
    }

    if (Timebase_Elapsed(last_valid, STALE_MS))
    {
        Acceleration_Invalidate(ACCELERATION_STALE);
        have_sample = false;
        state = BMA510_VALIDATION_FAULT;

        if (!fault_reported)
        {
            Validation_Log("[BMA510] DATA STALE\r\n");
            fault_reported = true;
        }
    }

    if (Timebase_Elapsed(last_report, REPORT_MS))
    {
        const uint32_t now = Timebase_NowMs();
        const uint32_t elapsed_ms = now - last_report;
        last_report = now;

        if (have_sample && (observed != 0U))
        {
            Report(elapsed_ms);
        }

        observed = 0U;
        max_read_ms = 0U;
        max_gap_ms = 0U;
        max_health_ms = 0U;
    }

    return state;
}
