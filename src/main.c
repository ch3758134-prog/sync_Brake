/**
 * @file main.c
 * @brief EVB 启动及 LCD 台架任务组织；不启用任何制动功率。
 */

#include "board_cfg.h"
#include "lcd_validation.h"
#include "timebase.h"
#include "timer.h"

static bool backlight_ready;

static void Stop(void)
{
    if (backlight_ready)
    {
        (void)Backlight_Set(0U);
    }

    /* 仅隔离 EVB 失败观察，不是产品安全状态机。 */
    (void)Gpio_Write(BOARD_LED_RED, false);

    for (;;)
    {
    }
}

static void TimerCallback(void)
{
    (void)Gpio_Toggle(BOARD_LED_BLUE);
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

    if (!Timer_Init(BOARD_TIMER_PRIORITY) ||
        !Timer_Configure(BOARD_LED_TIMER_CHANNEL, 500000U, TimerCallback) ||
        !Timer_Start(BOARD_LED_TIMER_CHANNEL) ||
        !Timebase_Init(BOARD_TIMEBASE_CHANNEL))
    {
        LcdValidation_Log("[SYS] TIMER/TIMEBASE ERROR\r\n");
        Stop();
    }

    if (Board_BacklightConfig.enabled)
    {
        backlight_ready = Backlight_Init(&Board_BacklightConfig);

        if (!backlight_ready || !Backlight_Set(BOARD_LCD_DEFAULT_BACKLIGHT))
        {
            LcdValidation_Log("[LCD] BACKLIGHT INIT ERROR\r\n");
            Stop();
        }
    }

    if (!St7565r_Init(&Board_LcdConfig) || !LcdValidation_Init())
    {
        LcdValidation_Log("[LCD] INIT ERROR\r\n");
        Stop();
    }

    (void)Gpio_Write(BOARD_LED_GREEN, false);

    for (;;)
    {
        if (!LcdValidation_Run())
        {
            Stop();
        }
    }
}
