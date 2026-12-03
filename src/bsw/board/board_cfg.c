/**
 * @file board_cfg.c
 * @brief YTM32B1LE0 EVB Q64 Rev.A 时钟、GPIO、UART 及 I2C 资源配置。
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

/* Rev.A 手册 §4：板载 USB 转串口连接 UART1，PTC9 TX / PTC8 RX。 */
const Uart_Config Board_UartConfig =
{
    .instance = 1U,
    .tx = {GPIO_PORT_C, 9U, 2U},
    .rx = {GPIO_PORT_C, 8U, 2U},
    .baud_rate = 115200U,
    .data_bits = 8U,
    .stop_bits = 1U,
    .parity = UART_PARITY_NONE
};

/* Rev.A 手册 §9：板载 EEPROM 的 I2C0，PTD1 SCL / PTD0 SDA，J8。 */
const I2c_Config Board_I2cConfig =
{
    .instance = 0U,
    .scl = {GPIO_PORT_D, 1U, 5U},
    .sda = {GPIO_PORT_D, 0U, 5U},
    .baud_rate_hz = 100000U,
    .irq_priority = 2U
};
