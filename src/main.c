/**
 * @file main.c
 * @brief EVB LCD 与 BMA510 累计联调入口；不启用蓝牙或任何制动功率。
 */

#include "acceleration.h"
#include "board_cfg.h"
#include "bma510_validation.h"
#include "lcd_validation.h"
#include "timebase.h"
#include "timer.h"
#include "validation_log.h"

#define HEARTBEAT_HALF_MS (500U)

static bool backlight_ready;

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

    Validation_Log("[SYS] EVB V2 J18 LCD / J17 BMA510; BLE OFF\r\n");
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

    for (;;)
    {
        const Bma510Validation_State sensor = Bma510Validation_Run();
        const Acceleration_State acceleration = Acceleration_Get(Timebase_NowMs());

        if (lcd_ready && !LcdValidation_Run(&acceleration))
        {
            lcd_ready = false;
            DisableBacklight();
        }

        UpdateIndicators(lcd_ready, sensor);
    }
}
