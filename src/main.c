/**
 * @file main.c
 * @brief EVB GPIO 输出验证：三个用户 LED 常亮。
 * @note 仅用于隔离制动功率的评估板。
 */

#include "board_cfg.h"
#include "bs_clock.h"
#include "gpio.h"

int main(void)
{
    /* 保持现有系统时钟和 GPIO 配置。 */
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

    /* 三个 LED 均低电平点亮，不依赖定时器或中断。 */
    (void)Gpio_Write(BOARD_LED_BLUE, false);
    (void)Gpio_Write(BOARD_LED_GREEN, false);
    (void)Gpio_Write(BOARD_LED_RED, false);

    for (;;)
    {
    }
}
