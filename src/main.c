/**
 * @file main.c
 * @brief EVB LCD 与 BMA510 累计联调入口；不启用蓝牙或任何制动功率。
 */

#include "acceleration.h"

#include <stddef.h>
#include "board_cfg.h"
#include "bma510_validation.h"
#include "lcd_validation.h"
#include "product_bench.h"
#include "parameter_flash.h"
#include "timebase.h"
#include "timer.h"
#include "validation_log.h"

#define HEARTBEAT_HALF_MS (500U)
#define SCHEDULE_REPORT_MS (1000U)

static bool backlight_ready;
static uint32_t counter_per_us;
static bool counter_ready;

typedef struct
{
    uint32_t lcd_us;
    uint32_t storage_us;
    uint32_t loop_us;
    uint32_t tick_loss_us;
    uint32_t mono_diff_us;
} RuntimeTiming;
static ParameterFlash_Context flash_context = {{0U, 512U}};
static ParameterStore_Backend flash_backend;

static void DisableBacklight(void)
{
    if (backlight_ready)
    {
        (void)Backlight_Set(0U);
        backlight_ready = false;
    }
}

static void Stop(void)
{
    DisableBacklight();
    (void)Gpio_Write(BOARD_LED_GREEN, true);
    (void)Gpio_Write(BOARD_LED_RED, false);

    /* 基础设施失败无法继续执行台架任务；非产品安全状态机。 */
    for (;;)
    {
    }
}

/* 主循环执行心跳，不能用独立 ISR 的正常运行代替主循环活性。 */
static void UpdateIndicators(bool lcd_ready, Bma510Validation_State sensor)
{
    static uint32_t last_toggle;
    const bool fault = !lcd_ready || (sensor == BMA510_VALIDATION_FAULT);
    const bool valid = !fault && (sensor == BMA510_VALIDATION_VALID);

    if (Timebase_Elapsed(last_toggle, HEARTBEAT_HALF_MS))
    {
        last_toggle = Timebase_NowMs();
        (void)Gpio_Toggle(BOARD_LED_BLUE);
    }

    /* 板载 LED 低有效；HMI 模拟故障不驱动实际诊断红灯。 */
    (void)Gpio_Write(BOARD_LED_GREEN, !valid);
    (void)Gpio_Write(BOARD_LED_RED, !fault);
}

/* 运行开销只作台架统计；1ms计数分辨率，不是最坏执行时间证明。 */
static void RecordMaximum(uint32_t *maximum, uint32_t elapsed)
{
    if (elapsed > *maximum)
    {
        *maximum = elapsed;
    }
}

static void FormatMetric(char *field, uint32_t value, uint8_t width)
{
    const uint32_t limit = (width == 5U) ? 99999U : 999999999U;
    value = (value > limit) ? limit : value;

    while (width > 0U)
    {
        --width;
        field[width] = (char)('0' + value % 10U);
        value /= 10U;
    }
}

static void ReportSchedule(uint32_t lcd_ms, uint32_t log_ms, uint32_t loop_ms)
{
    char line[] = "[SCHED] lcdMax=00000ms logMax=00000ms loopMax=00000ms drop=000000000\r\n";
    FormatMetric(&line[15], lcd_ms, 5U);
    FormatMetric(&line[30], log_ms, 5U);
    FormatMetric(&line[46], loop_ms, 5U);
    FormatMetric(&line[59], Validation_LogDropped(), 9U);
    Validation_Log(line);
}

/* CH1与CH0共享慢速总线，但不依赖1ms ISR累加；非独立振荡器。 */
static void InitTimingCounter(void)
{
    Clock_Frequencies frequencies;
    uint32_t before;
    uint32_t after;

    counter_ready = Clock_Read(&frequencies) && (frequencies.slow_hz >= 1000000U) &&
                    ((frequencies.slow_hz % 1000000U) == 0U) &&
                    Timer_StartCounter(BOARD_TIMING_COUNTER_CHANNEL) &&
                    Timer_ReadCounter(BOARD_TIMING_COUNTER_CHANNEL, &before);
    if (counter_ready)
    {
        counter_per_us = frequencies.slow_hz / 1000000U;
        const uint32_t start = Timebase_NowMs();

        /* 启动自检有界，不依赖时基必须前进；失败只撤销统计。 */
        for (uint32_t poll = 0U; poll < 100000U; ++poll)
        {
            if (Timebase_Elapsed(start, 2U))
            {
                break;
            }
        }

        counter_ready = Timer_ReadCounter(BOARD_TIMING_COUNTER_CHANNEL, &after) &&
                        ((before - after) >= counter_per_us * 500U) &&
                        ((before - after) <= counter_per_us * 10000U);
    }

    Validation_Log(counter_ready ? "[HW TIME] COUNTER READY; CH1\r\n" : "[HW TIME] COUNTER UNAVAILABLE\r\n");
}

static uint32_t Stamp(void)
{
    uint32_t count = 0U;

    if (counter_ready && !Timer_ReadCounter(BOARD_TIMING_COUNTER_CHANNEL, &count))
    {
        counter_ready = false;
        Validation_Log("[HW TIME] COUNTER READ ERROR\r\n");
    }

    return count;
}

static uint32_t ElapsedUs(uint32_t start, uint32_t end)
{
    return counter_ready ? (start - end) / counter_per_us : 0U;
}

static void ReportHardware(const RuntimeTiming *timing)
{
    if (!counter_ready)
    {
        return;
    }

    char line[] = "[HW TIME] lcd=000000000us store=000000000us loop=000000000us tickDiff=000000000us\r\n";
    FormatMetric(&line[14], timing->lcd_us, 9U);
    FormatMetric(&line[32], timing->storage_us, 9U);
    FormatMetric(&line[49], timing->loop_us, 9U);
    FormatMetric(&line[70], timing->tick_loss_us, 9U);
    Validation_Log(line);
    char compare[] = "[TIMEBASE] storeMonoDiff=000000000us\r\n";
    FormatMetric(&compare[25], timing->mono_diff_us, 9U);
    Validation_Log(compare);
}

int main(void)
{
    if (!Clock_Init(&Board_ClockConfig) || !Gpio_Init(Board_GpioConfig, BOARD_GPIO_COUNT))
    {
        Stop();
    }

    if (!Uart_Init(&Board_UartConfig))
    {
        Stop();
    }

    if (!Timer_Init(BOARD_TIMER_PRIORITY) || !Timebase_Init(BOARD_TIMEBASE_CHANNEL))
    {
        Validation_Log("[SYS] TIMER/TIMEBASE ERROR\r\n");
        Stop();
    }

    InitTimingCounter();

    if (!counter_ready || !Timebase_UseCounter(BOARD_TIMING_COUNTER_CHANNEL, counter_per_us * 1000000U))
    {
        Validation_Log("[TIMEBASE] HARDWARE SOURCE ERROR\r\n");
        Stop();
    }

    Validation_Log("[TIMEBASE] CH1 MONOTONIC; CH0 REFERENCE\r\n");
    Validation_Log("[SYS] EVB V2 J18 LCD / J17 BMA510; BLE OFF\r\n");

    if (!ProductBench_Init())
    {
        Stop();
    }
    if (Flash_Init(&Board_ParameterFlashConfig) && ParameterFlash_Bind(&flash_context, &flash_backend))
    {
        ProductBench_UseStorage(&flash_backend);
    }
    else
    {
        ProductBench_UseStorage(NULL);
    }

    bool lcd_ready = true;

    if (Board_BacklightConfig.enabled)
    {
        backlight_ready = Backlight_Init(&Board_BacklightConfig);
        lcd_ready = backlight_ready && Backlight_Set(BOARD_LCD_DEFAULT_BACKLIGHT);

        if (!lcd_ready)
        {
            Validation_Log("[LCD] BACKLIGHT INIT ERROR\r\n");
        }
    }

    if (lcd_ready)
    {
        lcd_ready = St7565r_Init(&Board_LcdConfig) && LcdValidation_Init();

        if (!lcd_ready)
        {
            Validation_Log("[LCD] INIT ERROR\r\n");
        }
    }

    if (!lcd_ready)
    {
        DisableBacklight();
        (void)Gpio_Write(BOARD_LED_RED, false);
    }

    Bma510Validation_Init();
    Validation_LogStartAsync();
    Validation_Log("[SYS] RUNTIME LOG NONBLOCKING; LCD 0.01G\r\n");

    uint32_t last_schedule = Timebase_NowMs();
    uint32_t lcd_max_ms = 0U;
    uint32_t log_max_ms = 0U;
    uint32_t loop_max_ms = 0U;
    RuntimeTiming hardware = {0};

    for (;;)
    {
        const uint32_t loop_hw = Stamp();
        const uint32_t loop_start = Timebase_NowMs();
        const Bma510Validation_State sensor = Bma510Validation_Run();
        const Acceleration_State acceleration = Acceleration_Get(Timebase_NowMs());

        const bool cycle_ran = ProductBench_Run(&acceleration, sensor == BMA510_VALIDATION_FAULT,
                                                lcd_ready, Timebase_NowMs());
        /* 台架：仅在业务检查刚完成时安排到期保存，与LCD工作互斥。 */
        const bool store_due = cycle_ran && ProductBench_StorageDue(Timebase_NowMs());
        const uint32_t lcd_hw = Stamp();
        const uint32_t lcd_start = Timebase_NowMs();

        if (!store_due && lcd_ready && !LcdValidation_Run(&acceleration))
        {
            lcd_ready = false;
            DisableBacklight();
        }

        RecordMaximum(&lcd_max_ms, Timebase_NowMs() - lcd_start);
        RecordMaximum(&hardware.lcd_us, ElapsedUs(lcd_hw, Stamp()));
        const uint32_t storage_hw = Stamp();
        const uint32_t storage_tick = Timebase_NowMs();
        const uint32_t storage_irq = Timebase_IrqNowMs();
        /* 仅本固件的隔离功率台架许可；禁止移植为车辆运行许可。 */
        ProductBench_RunStorage(storage_tick, store_due);
        const uint32_t storage_us = ElapsedUs(storage_hw, Stamp());
        RecordMaximum(&hardware.storage_us, storage_us);
        const uint32_t mono_us = (Timebase_NowMs() - storage_tick) * 1000U;
        const uint32_t tick_us = (Timebase_IrqNowMs() - storage_irq) * 1000U;
        RecordMaximum(&hardware.tick_loss_us, (storage_us > tick_us) ? storage_us - tick_us : 0U);
        const uint32_t diff = (storage_us > mono_us) ? storage_us - mono_us : mono_us - storage_us;
        RecordMaximum(&hardware.mono_diff_us, diff);

        if (!Timebase_IsReady() || !counter_ready)
        {
            Validation_Log("[TIMEBASE] SOURCE FAILED; STOP BENCH\r\n");
            Stop();
        }
        UpdateIndicators(lcd_ready, sensor);

        const uint32_t log_start = Timebase_NowMs();
        Validation_LogRun();
        RecordMaximum(&log_max_ms, Timebase_NowMs() - log_start);
        RecordMaximum(&loop_max_ms, Timebase_NowMs() - loop_start);
        RecordMaximum(&hardware.loop_us, ElapsedUs(loop_hw, Stamp()));

        if (Timebase_Elapsed(last_schedule, SCHEDULE_REPORT_MS))
        {
            last_schedule = Timebase_NowMs();
            ReportSchedule(lcd_max_ms, log_max_ms, loop_max_ms);
            ProductBench_Report();
            ReportHardware(&hardware);
            hardware = (RuntimeTiming){0};
            lcd_max_ms = 0U;
            log_max_ms = 0U;
            loop_max_ms = 0U;
        }
    }
}
