/**
 * @file board_cfg.c
 * @brief YTM32B1LE0 EVB Q64 Rev.A 时钟、GPIO、UART 及 I2C 资源配置。
 */

#include "board_cfg.h"
#include "board.h"
#if BOARD_LCD_HARDWARE_SPI
#include "spi2.h"
#endif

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
    },
    /* EVB Rev.A J18-9～16：CS 先置高，RESET 保持低，SCL/SDA/A0 空闲低。 */
    [BOARD_LCD_CS] =
    {
        .port = GPIO_PORT_C,
        .pin = 1U,
        .direction = GPIO_OUTPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = true
    },
    [BOARD_LCD_RESET] =
    {
        .port = GPIO_PORT_C,
        .pin = 17U,
        .direction = GPIO_OUTPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = false
    },
    [BOARD_LCD_A0] =
    {
        .port = GPIO_PORT_C,
        .pin = 0U,
        .direction = GPIO_OUTPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = false
    },
    [BOARD_LCD_SCL] =
    {
        .port = GPIO_PORT_C,
        .pin = 16U,
        .direction = GPIO_OUTPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = false
    },
    [BOARD_LCD_SDA] =
    {
        .port = GPIO_PORT_C,
        .pin = 15U,
        .direction = GPIO_OUTPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = false
    },
    [BOARD_LCD_RED] =
    {
        .port = GPIO_PORT_C,
        .pin = 14U,
        .direction = BOARD_LCD_BACKLIGHT_ENABLED ? GPIO_OUTPUT : GPIO_INPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = !BOARD_LCD_RED_ACTIVE_HIGH
    },
    [BOARD_LCD_GREEN] =
    {
        .port = GPIO_PORT_B,
        .pin = 3U,
        .direction = BOARD_LCD_BACKLIGHT_ENABLED ? GPIO_OUTPUT : GPIO_INPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = !BOARD_LCD_GREEN_ACTIVE_HIGH
    },
    [BOARD_LCD_BLUE] =
    {
        .port = GPIO_PORT_B,
        .pin = 2U,
        .direction = BOARD_LCD_BACKLIGHT_ENABLED ? GPIO_OUTPUT : GPIO_INPUT,
        .pull = GPIO_PULL_NONE,
        .initial_high = !BOARD_LCD_BLUE_ACTIVE_HIGH
    },
    /* Rev.A p9: J18-1/2/3 均为独立空闲 GPIO，外接常开无源按键。 */
    [BOARD_PANEL_MINUS] =
    {
        .port = GPIO_PORT_E,
        .pin = 8U,
        .direction = GPIO_INPUT,
        .pull = GPIO_PULL_UP
    },
    [BOARD_PANEL_CONFIRM] =
    {
        .port = GPIO_PORT_B,
        .pin = 5U,
        .direction = GPIO_INPUT,
        .pull = GPIO_PULL_UP
    },
    [BOARD_PANEL_PLUS] =
    {
        .port = GPIO_PORT_B,
        .pin = 4U,
        .direction = GPIO_INPUT,
        .pull = GPIO_PULL_UP
    }
};

/* LE0 SDK features: 2KB DFlash，末两512B扇区专用于隔离台架参数。 */
const Flash_Config Board_ParameterFlashConfig =
{
    .base_address = UINT32_C(0x10000400),
    .size_bytes = 1024U,
    .allow_write = true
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

/* 芯片 Rev.2.0 表31：J17-1/2 PTD1/0 ALT5 为 I2C1；板卡手册实例名有误。 */
const I2c_Config Board_I2cConfig =
{
    .instance = 1U,
    .scl = {GPIO_PORT_D, 1U, 5U},
    .sda = {GPIO_PORT_D, 0U, 5U},
    .baud_rate_hz = 100000U,
    .irq_priority = 2U,
    .software_mode = false  /* 恢复硬件 I2C1；同孔位 GPIO I2C 保留备用。 */
};

/* BMA510 首轮台架基线：Bosch Figure 6，100 Hz、±2g。 */
const Bma510_Config Board_Bma510Config =
{
    .bus_config = &Board_I2cConfig,
    .odr_hz = 100U,
    .range_g = 2U,
    .reset_via_gpio = true  /* 启动软复位事务采用已验证的GPIO路径，采样使用硬件I2C1。 */
};

/* HD26675T：沿用 LCD 收敛参数；仅迁移 GPIO 接线。 */
const St7565r_Config Board_LcdConfig =
{
    .cs = BOARD_LCD_CS,
    .reset = BOARD_LCD_RESET,
    .a0 = BOARD_LCD_A0,
    .scl = BOARD_LCD_SCL,
    .sda = BOARD_LCD_SDA,
    /* 负责人实测 EV=30 白光下可接受；最终偏压及温度验证待补。 */
    .contrast = 30U,
    /* ST7565R Ver.1.7c p.33–34/50：保留已实测的 A2/25 命令，不提高偏压。 */
    .resistor_ratio_code = 5U,
    .bias_1_7 = false,
    /* SEG 反向时左边缘存在疑似缺列；4 为当前面板映射候选，须全屏边框确认。 */
    .column_offset = 4U,
    /* LINE=32 实板首页已无半屏循环错位；完整边界仍须复核。 */
    .start_line = 32U,
    .segment_reverse = true,
    .common_reverse = false,
#if BOARD_LCD_HARDWARE_SPI
    .transport_init = Board_LcdSpiInit,
    .transport_write = Spi2_Write
#endif
};

const Backlight_Config Board_BacklightConfig =
{
    .red = BOARD_LCD_RED,
    .green = BOARD_LCD_GREEN,
    .blue = BOARD_LCD_BLUE,
    .red_active_high = BOARD_LCD_RED_ACTIVE_HIGH != 0U,
    .green_active_high = BOARD_LCD_GREEN_ACTIVE_HIGH != 0U,
    .blue_active_high = BOARD_LCD_BLUE_ACTIVE_HIGH != 0U,
    .enabled = BOARD_LCD_BACKLIGHT_ENABLED != 0U,
    .max_active_channels = BOARD_LCD_BACKLIGHT_MAX_CHANNELS
};
