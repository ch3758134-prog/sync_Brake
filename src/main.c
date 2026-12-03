/**
 * @file main.c
 * @brief EVB Timebase 与 OSIF 延时验证，保留独立 CH1 中断观察。
 * @note 仅用于隔离制动功率的评估板。
 */

#include "board_cfg.h"
#include "bs_clock.h"
#include "gpio.h"
#include "osif.h"
#include "timebase.h"
#include "timer.h"

/* CH1 独立于 CH0 时间基准和主循环。 */
static void TimerCallback(void)
{
    (void)Gpio_Toggle(BOARD_LED_BLUE);
}

int main(void)
{
    if (!Clock_Init(&Board_ClockConfig) ||
        !Gpio_Init(Board_GpioConfig, BOARD_GPIO_COUNT))
    {
        for (;;)
        {
        }
    }

    (void)Gpio_Write(BOARD_LED_GREEN, false);

    /* 保留已验证的 500 ms 定时中断作为独立观察通道。 */
    if (!Timer_Init(BOARD_TIMER_PRIORITY) ||
        !Timer_Configure(BOARD_LED_TIMER_CHANNEL, 500000U, TimerCallback) ||
        !Timer_Start(BOARD_LED_TIMER_CHANNEL))
    {
        (void)Gpio_Write(BOARD_LED_RED, false);
        for (;;)
        {
        }
    }

    /* CH0 提供统一 1 ms 时间基准。 */
    if (!Timebase_Init(BOARD_TIMEBASE_CHANNEL))
    {
        (void)Gpio_Write(BOARD_LED_RED, false);
        for (;;)
        {
        }
    }

    uint32_t green_last_ms = Timebase_NowMs();

    for (;;)
    {
        /* 使用 Timebase 判断周期，绿灯约每 1000 ms 翻转。 */
        if (Timebase_Elapsed(green_last_ms, 1000U))
        {
            green_last_ms = Timebase_NowMs();
            (void)Gpio_Toggle(BOARD_LED_GREEN);
        }

        /* OSIF 延时依赖 CH0；每次返回后翻转红灯。 */
        OSIF_TimeDelay(250U);
        (void)Gpio_Toggle(BOARD_LED_RED);
    }
}
