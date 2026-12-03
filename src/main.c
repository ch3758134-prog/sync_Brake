/**
 * @file main.c
 * @brief EVB UART 驱动正常使用验证：启动提示及字节回显。
 * @note 仅用于隔离制动功率的评估板。
 */

#include "board_cfg.h"
#include "bs_clock.h"
#include "gpio.h"
#include "uart.h"

/* 仅验证程序等待 TX 可写；正式应用应按自身周期及超时策略处理 BUSY。 */
static bool SendByte(uint8_t data)
{
    Uart_Result result;

    do
    {
        result = Uart_TryWriteByte(Board_UartConfig.instance, data);
    } while (result == UART_RESULT_BUSY);

    return result == UART_RESULT_OK;
}

int main(void)
{
    if (!Clock_Init(&Board_ClockConfig) ||
        !Gpio_Init(Board_GpioConfig, BOARD_GPIO_COUNT))
    {
        for (;;)
        {
        }
    }

    if (!Uart_Init(&Board_UartConfig))
    {
        (void)Gpio_Write(BOARD_LED_RED, false);
        for (;;)
        {
        }
    }

    (void)Gpio_Write(BOARD_LED_GREEN, false);

    static const uint8_t message[] = "BrakeSync UART1 Ready!\r\nUART TX OK\r\n";

    for (uint32_t index = 0U; index < (sizeof(message) - 1U); ++index)
    {
        if (!SendByte(message[index]))
        {
            (void)Gpio_Write(BOARD_LED_RED, false);
            for (;;)
            {
            }
        }
    }

    for (;;)
    {
        uint8_t data;
        const Uart_Result result = Uart_TryReadByte(Board_UartConfig.instance, &data);

        if (result == UART_RESULT_OK)
        {
            if (SendByte(data))
            {
                (void)Gpio_Write(BOARD_LED_RED, true);
                (void)Gpio_Toggle(BOARD_LED_BLUE);
            }
            else
            {
                (void)Gpio_Write(BOARD_LED_RED, false);
            }
        }
        else if (result != UART_RESULT_BUSY)
        {
            (void)Gpio_Write(BOARD_LED_RED, false);
        }
    }
}
