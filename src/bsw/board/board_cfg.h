/**
 * @file board_cfg.h
 * @brief EVB Q64 Rev.A 板级资源声明，不代表量产板引脚分配。
 */
#ifndef BSW_BOARD_CFG_H
#define BSW_BOARD_CFG_H

#include "bs_clock.h"
#include "gpio.h"
#include "i2c.h"
#include "uart.h"
#include "st7565r.h"
#include "backlight.h"

/* GPIO 配置表的逻辑通道，供 Board 和 LED 模块使用。 */
typedef enum
{
    BOARD_LED_BLUE,
    BOARD_LED_GREEN,
    BOARD_LED_RED,
    BOARD_KEY1,
    BOARD_KEY2,
    BOARD_LCD_CS,
    BOARD_LCD_RESET,
    BOARD_LCD_A0,
    BOARD_LCD_SCL,
    BOARD_LCD_SDA,
    BOARD_LCD_RED,
    BOARD_LCD_GREEN,
    BOARD_LCD_BLUE,
    BOARD_GPIO_COUNT
} Board_Gpio;

extern const Clock_Config Board_ClockConfig;
extern const Gpio_Config Board_GpioConfig[BOARD_GPIO_COUNT];
extern const Uart_Config Board_UartConfig;
extern const I2c_Config Board_I2cConfig;
extern const St7565r_Config Board_LcdConfig;
extern const Backlight_Config Board_BacklightConfig;

/* EVB 点屏候选：控制端暂按高有效。接线前须确认外部限流、开关、电源和极性。 */
#define BOARD_LCD_BACKLIGHT_ENABLED (1U)
/* EVB 混色实测配置：允许 RGB 同时输出；总电流及供电能力仍待实测。 */
#define BOARD_LCD_BACKLIGHT_MAX_CHANNELS (3U)
#define BOARD_LCD_RED_ACTIVE_HIGH   (1U)
#define BOARD_LCD_GREEN_ACTIVE_HIGH (1U)
#define BOARD_LCD_BLUE_ACTIVE_HIGH  (1U)

/* 通道资源和中断优先级由本板统一分配。 */
#define BOARD_TIMEBASE_CHANNEL  (0U)
#define BOARD_TIMER_PRIORITY    (1U)
#define BOARD_GPIO_PRIORITY     (2U)

/* EVB 蓝灯定时中断示例使用 CH1；CH2/3 暂未分配。 */
#define BOARD_LED_TIMER_CHANNEL (1U)

#endif /* BSW_BOARD_CFG_H */
