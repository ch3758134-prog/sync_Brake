#ifndef BRAKESYNC_BOARD_CFG_H
#define BRAKESYNC_BOARD_CFG_H
#include "bs_clock.h"
#include "gpio.h"
/* EVB Q64 Rev.A，不是量产板资源分配。 */
typedef enum { BOARD_LED_BLUE, BOARD_LED_GREEN, BOARD_LED_RED, BOARD_KEY1, BOARD_KEY2, BOARD_GPIO_COUNT } Board_Gpio;
extern const Clock_Config Board_ClockConfig;
extern const Gpio_Config Board_GpioConfig[BOARD_GPIO_COUNT];
#define BOARD_TIMEBASE_CHANNEL 0U
#define BOARD_TIMER_PRIORITY 1U
#define BOARD_GPIO_PRIORITY 2U
#endif
