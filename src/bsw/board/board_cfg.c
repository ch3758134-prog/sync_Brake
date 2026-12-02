#include "board_cfg.h"
/* FIRC 48MHz /2 /1 /2；RWS=1 保留 Flash 访问余量。 */
const Clock_Config Board_ClockConfig = {2U, 1U, 2U, 1U};
const Gpio_Config Board_GpioConfig[BOARD_GPIO_COUNT] = {
    [BOARD_LED_BLUE]  = {GPIO_PORT_D, 7U, GPIO_OUTPUT, GPIO_PULL_NONE, true},
    [BOARD_LED_GREEN] = {GPIO_PORT_D, 6U, GPIO_OUTPUT, GPIO_PULL_NONE, true},
    [BOARD_LED_RED]   = {GPIO_PORT_D, 5U, GPIO_OUTPUT, GPIO_PULL_NONE, true},
    [BOARD_KEY1]      = {GPIO_PORT_E, 0U, GPIO_INPUT, GPIO_PULL_UP, false},
    [BOARD_KEY2]      = {GPIO_PORT_E, 1U, GPIO_INPUT, GPIO_PULL_UP, false}
};
