/**
 * @file main.c
 * @brief EVB 板载 USB-UART1 收发验证，115200 8N1。
 * @note 仅用于隔离制动功率的评估板；轮询接口可能无限等待。
 */

#include "board_cfg.h"
#include "bs_clock.h"
#include "clock_manager.h"
#include "gpio.h"
#include "pins_driver.h"
#include "uart_driver.h"

/* EVB Rev.A 手册第 4 节：PTC9 TX、PTC8 RX，均为 ALT2。 */
#define UART_INSTANCE (1U)
#define UART_BAUD_RATE (115200U)
#define UART_TX_PIN (9U)
#define UART_RX_PIN (8U)

/* SDK 保存此状态对象的地址，必须在整个 UART 使用期间有效。 */
static uart_state_t uart_state;

int main(void)
{
    if (!Clock_Init(&Board_ClockConfig) ||
        !Gpio_Init(Board_GpioConfig, BOARD_GPIO_COUNT))
    {
        for (;;)
        {
            /* 系统时钟或 GPIO 初始化失败。 */
        }
    }

    /* UART1 使用独立 IPC 功能时钟，不使用 pTMR 的慢速总线频率。 */
    CLOCK_DRV_SetModuleClock(UART1_CLK, false, CLK_SRC_FIRC, DIV_BY_1);
    CLOCK_DRV_SetModuleClock(UART1_CLK, true, CLK_SRC_FIRC, DIV_BY_1);

    uint32_t uart_clock_hz = 0U;
    if ((CLOCK_SYS_GetFreq(UART1_CLK, &uart_clock_hz) != STATUS_SUCCESS) ||
        (uart_clock_hz != FEATURE_SCU_FIRC_FREQ))
    {
        (void)Gpio_Write(BOARD_LED_RED, false);
        for (;;)
        {
            /* UART 功能时钟检查失败。 */
        }
    }

    /* 两路 UART 引脚均配置 ALT2，TX 禁用期间保持空闲高电平。 */
    pin_settings_config_t pin_config =
    {
        .base = PCTRLC,
        .pinPortIdx = UART_TX_PIN,
        .pullConfig = PCTRL_INTERNAL_PULL_UP_ENABLED,
        .rateSelect = PCTRL_SLOW_SLEW_RATE,
        .driveSelect = PCTRL_LOW_DRIVE_STRENGTH,
        .mux = PCTRL_MUX_ALT2,
        .intConfig = PCTRL_DMA_INT_DISABLED,
        .clearIntFlag = true,
        .gpioBase = GPIOC,
        .direction = GPIO_UNSPECIFIED_DIRECTION
    };

    (void)PINS_DRV_Init(1U, &pin_config);
    pin_config.pinPortIdx = UART_RX_PIN;
    (void)PINS_DRV_Init(1U, &pin_config);

    /* 明确开启 RX 输入通路，保留同端口其他引脚设置。 */
    const uint32_t rx_mask = UINT32_C(1) << UART_RX_PIN;
    PINS_DRV_SetPortInputDisable(GPIOC, PINS_DRV_GetPortInputDisable(GPIOC) & ~rx_mask);

    uart_user_config_t uart_config = {0};
    UART_DRV_GetDefaultConfig(&uart_config);
    uart_config.baudRate = UART_BAUD_RATE;

    if (UART_DRV_Init(UART_INSTANCE, &uart_state, &uart_config) != STATUS_SUCCESS)
    {
        (void)Gpio_Write(BOARD_LED_RED, false);
        for (;;)
        {
            /* UART 初始化失败。 */
        }
    }

    /* 绿灯常亮表示 UART 初始化接口已返回成功。 */
    (void)Gpio_Write(BOARD_LED_GREEN, false);

    static const uint8_t message[] = "BrakeSync UART1 Ready!\r\nUART TX OK\r\n";
    if (UART_DRV_SendDataPolling(UART_INSTANCE, message, sizeof(message) - 1U) != STATUS_SUCCESS)
    {
        (void)Gpio_Write(BOARD_LED_RED, false);
        for (;;)
        {
            /* 启动提示发送失败。 */
        }
    }

    for (;;)
    {
        /* 每次接收一个字节，原样回显；不依赖 Timebase 或 OSIF 延时。 */
        uint8_t data;
        if ((UART_DRV_ReceiveDataPolling(UART_INSTANCE, &data, 1U) == STATUS_SUCCESS) &&
            (UART_DRV_SendDataPolling(UART_INSTANCE, &data, 1U) == STATUS_SUCCESS))
        {
            (void)Gpio_Write(BOARD_LED_RED, true);
            (void)Gpio_Toggle(BOARD_LED_BLUE);
        }
        else
        {
            (void)Gpio_Write(BOARD_LED_RED, false);
        }
    }
}
