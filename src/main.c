/**
 * @file main.c
 * @brief EVB pTMR 初始化分步定位，使用三个已验证的 GPIO 输出。
 * @note 仅用于隔离制动功率的评估板。
 */

#include "board_cfg.h"
#include "bs_clock.h"
#include "gpio.h"
#include "interrupt.h"
#include "timer.h"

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

    /* 绿灯灭：Timer_Init 已返回成功；蓝、红保持常亮。 */
    (void)Gpio_Write(BOARD_LED_GREEN, true);

    for (;;)
    {
    }
}
