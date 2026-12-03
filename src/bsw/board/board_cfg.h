/**
 * @file board_cfg.h
 * @brief EVB Q64 Rev.A 板级资源声明，不代表量产板引脚分配。
 */
#ifndef BSW_BOARD_CFG_H
#define BSW_BOARD_CFG_H

#include "bs_clock.h"
#include "gpio.h"

/* GPIO 配置表的逻辑通道，供 Board 和 LED 模块使用。 */
typedef enum
{
    BOARD_LED_BLUE,
    BOARD_LED_GREEN,
    BOARD_LED_RED,
    BOARD_KEY1,
    BOARD_KEY2,
    BOARD_GPIO_COUNT
} Board_Gpio;

extern const Clock_Config Board_ClockConfig;
extern const Gpio_Config Board_GpioConfig[BOARD_GPIO_COUNT];

/* 通道资源和中断优先级由本板统一分配。 */
#define BOARD_TIMEBASE_CHANNEL  (0U)
#define BOARD_TIMER_PRIORITY    (1U)
#define BOARD_GPIO_PRIORITY     (2U)

/* 仅供 W1 专项验证临时占用，正式产品不得沿用该分配。 */
#define BOARD_TEST_TIMER_1      (1U)
#define BOARD_TEST_TIMER_2      (2U)
#define BOARD_TEST_TIMER_3      (3U)

#endif /* BSW_BOARD_CFG_H */
