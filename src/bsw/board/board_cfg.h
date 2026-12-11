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
#include "bma510.h"
#include "flash.h"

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
    BOARD_PANEL_MINUS,
    BOARD_PANEL_CONFIRM,
    BOARD_PANEL_PLUS,
    BOARD_GPIO_COUNT
} Board_Gpio;

extern const Clock_Config Board_ClockConfig;
extern const Gpio_Config Board_GpioConfig[BOARD_GPIO_COUNT];
extern const Uart_Config Board_UartConfig;
extern const I2c_Config Board_I2cConfig;
extern const Bma510_Config Board_Bma510Config;
extern const St7565r_Config Board_LcdConfig;
extern const Backlight_Config Board_BacklightConfig;
extern const Flash_Config Board_ParameterFlashConfig;

/* EVB 点屏候选：控制端暂按高有效。接线前须确认外部限流、开关、电源和极性。 */
#define BOARD_LCD_BACKLIGHT_ENABLED (1U)
/* EVB 混色实测配置：允许 RGB 同时输出；总电流及供电能力仍待实测。 */
#define BOARD_LCD_BACKLIGHT_MAX_CHANNELS (3U)
#define BOARD_LCD_RED_ACTIVE_HIGH   (1U)
#define BOARD_LCD_GREEN_ACTIVE_HIGH (1U)
#define BOARD_LCD_BLUE_ACTIVE_HIGH  (1U)
#define BOARD_LCD_DEFAULT_BACKLIGHT (BACKLIGHT_RED | BACKLIGHT_GREEN | BACKLIGHT_BLUE)

/* GCC 默认硬件 SPI；GPIO SPI 回退共用 J18-12/13 物理引脚。 */
#ifndef BOARD_LCD_HARDWARE_SPI
#define BOARD_LCD_HARDWARE_SPI (0U)
#endif

/* Rev.2.0 Pinmux Table / Rev.A J18：SPI2 SCK=PTC16、SOUT=PTC15，均 ALT4。 */
#define BOARD_LCD_SPI_SCK_PIN  (16U)
#define BOARD_LCD_SPI_SOUT_PIN (15U)
#define BOARD_LCD_SPI_MUX      (4U)
#define BOARD_LCD_SPI_CLOCK_HZ (12000000U)
#define BOARD_LCD_SPI_BAUD_HZ  (1000000U)

/* 通道资源和中断优先级由本板统一分配。 */
#define BOARD_TIMEBASE_CHANNEL  (0U)
#define BOARD_TIMER_PRIORITY    (1U)
#define BOARD_GPIO_PRIORITY     (2U)

/* CH1独占耗时测量；CH2/3未分配。板载LED心跳仍使用主循环Timebase。 */
#define BOARD_TIMING_COUNTER_CHANNEL (1U)

#endif /* BSW_BOARD_CFG_H */
