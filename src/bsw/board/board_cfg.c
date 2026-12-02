/**
 * @file board_cfg.c
 * @brief YTM32B1LE0 EVB Q64 Rev.A 时钟及 GPIO 资源配置。
 */

#include "board_cfg.h"

/* FIRC 标称 48 MHz；Core/Fast/Slow 为 24/24/12 MHz，Flash RWS=1。 */
const Clock_Config Board_ClockConfig =
{
    .core_div = 2U,
    .fast_div = 1U,
    .slow_div = 2U,
    .flash_wait = 1U
};

/* Rev.A 手册 §6、§7：三个 LED 与两个用户按键均低有效。 */
const Gpio_Config Board_GpioConfig[BOARD_GPIO_COUNT] =
{
    [BOARD_LED_BLUE] =
    {
        .port = GPIO_PORT_D,
        .pin = 7U,
        .direction = GPIO_OUTPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = true
    },
    [BOARD_LED_GREEN] =
    {
        .port = GPIO_PORT_D,
        .pin = 6U,
        .direction = GPIO_OUTPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = true
    },
    [BOARD_LED_RED] =
    {
        .port = GPIO_PORT_D,
        .pin = 5U,
        .direction = GPIO_OUTPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = true
    },
    [BOARD_KEY1] =
    {
        .port = GPIO_PORT_E,
        .pin = 0U,
        .direction = GPIO_INPUT,
        .pull = GPIO_PULL_UP,
        .initial_high = false
    },
    [BOARD_KEY2] =
    {
        .port = GPIO_PORT_E,
        .pin = 1U,
        .direction = GPIO_INPUT,
        .pull = GPIO_PULL_UP,
        .initial_high = false
    }
};
