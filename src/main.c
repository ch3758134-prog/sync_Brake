/**
 * @file main.c
 * @brief EVB 分步验证：先 GPIO，再 pTMR，最后 Timebase 和 OSIF。
 * @note 仅用于隔离制动功率的评估板。
 */

#include "board_cfg.h"
#include "bs_clock.h"
#include "gpio.h"
#include "osif.h"
#include "timebase.h"
#include "timer.h"

/* CH1 每 500 ms 中断翻转蓝灯，不依赖主循环或 CH0。 */
static void TimerCallback(void)
{
    (void)Gpio_Toggle(BOARD_LED_BLUE);
}

int main(void)
{
    /* 单独初始化系统时钟及 GPIO，不提前启动定时器。 */
    if (!Clock_Init(&Board_ClockConfig))
    {
        for (;;)
        {
            /* 系统时钟初始化失败。 */
        }
    }

    if (!Gpio_Init(Board_GpioConfig, BOARD_GPIO_COUNT))
    {
        for (;;)
        {
            /* GPIO 初始化失败。 */
        }
    }

    /* 绿灯常亮：时钟和 GPIO 初始化已通过。 */
    (void)Gpio_Write(BOARD_LED_GREEN, false);

    if (!Timer_Init(BOARD_TIMER_PRIORITY))
    {
        for (;;)
        {
            /* pTMR 初始化失败。 */
        }
    }

    /* 红灯常亮：pTMR 模块初始化已返回成功。 */
    (void)Gpio_Write(BOARD_LED_RED, false);

    if (!Timer_Configure(BOARD_LED_TIMER_CHANNEL, 500000U, TimerCallback))
    {
        for (;;)
        {
            /* CH1 配置失败。 */
        }
    }

    if (!Timer_Start(BOARD_LED_TIMER_CHANNEL))
    {
        for (;;)
        {
            /* CH1 启动失败。 */
        }
    }

    /* CH1 已独立启动，再配置 CH0 作为 1 ms 时间基准。 */
    if (!Timebase_Init(BOARD_TIMEBASE_CHANNEL))
    {
        for (;;)
        {
            /* CH0 初始化失败。 */
        }
    }

    for (;;)
    {
        /* CH0 tick 持续推进时，红灯每 250 ms 翻转一次。 */
        OSIF_TimeDelay(250U);
        (void)Gpio_Toggle(BOARD_LED_RED);
    }
}
