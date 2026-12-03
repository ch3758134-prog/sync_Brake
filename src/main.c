/**
 * @file main.c
 * @brief EVB pTMR CH1 周期中断验证，不使用 Timebase 或 OSIF。
 * @note 仅用于隔离制动功率的评估板。
 */

#include "board_cfg.h"
#include "bs_clock.h"
#include "gpio.h"
#include "interrupt.h"
#include "timer.h"

/* CH1 每 500 ms 触发一次中断，在回调中翻转蓝灯。 */
static void TimerCallback(void)
{
    (void)Gpio_Toggle(BOARD_LED_BLUE);
}

int main(void)
{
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

    /* 绿灯亮：系统时钟及 GPIO 初始化完成。 */
    (void)Gpio_Write(BOARD_LED_GREEN, false);

    if (!Clock_EnablePeripheral(CLOCK_PERIPHERAL_PTMR))
    {
        for (;;)
        {
            /* pTMR 时钟使能或回读失败。 */
        }
    }

    /* 蓝灯亮：pTMR 时钟门控检查通过。 */
    (void)Gpio_Write(BOARD_LED_BLUE, false);

    if (!Interrupt_Configure(INTERRUPT_PTMR, BOARD_TIMER_PRIORITY))
    {
        for (;;)
        {
            /* NVIC 配置或优先级回读失败。 */
        }
    }

    /* 红灯亮：pTMR 中断配置完成，尚未使能中断。 */
    (void)Gpio_Write(BOARD_LED_RED, false);

    if (!Timer_Init(BOARD_TIMER_PRIORITY))
    {
        for (;;)
        {
            /* 定时器模块初始化失败。 */
        }
    }

    /* 保留上一轮已通过的初始化流程和灯态。 */
    (void)Gpio_Write(BOARD_LED_GREEN, true);

    /* CH1 配置为 500 ms 周期，暂不使用 CH0。 */
    if (!Timer_Configure(BOARD_LED_TIMER_CHANNEL, 500000U, TimerCallback))
    {
        for (;;)
        {
            /* CH1 配置失败：蓝、红常亮，绿灯灭。 */
        }
    }

    /* 绿灯亮：CH1 配置和重载值回读成功。 */
    (void)Gpio_Write(BOARD_LED_GREEN, false);

    if (!Timer_Start(BOARD_LED_TIMER_CHANNEL))
    {
        for (;;)
        {
            /* CH1 启动失败：三个灯常亮。 */
        }
    }

    /* 红灯灭：Timer_Start 已返回；蓝灯由中断回调翻转。 */
    (void)Gpio_Write(BOARD_LED_RED, true);

    for (;;)
    {
    }
}
