/**
 * @file validation_log.c
 * @brief 共用台架 UART 文本日志，单主循环调用，不参与产品控制。
 */

#include "validation_log.h"

#include "board_cfg.h"

#define TX_POLL_LIMIT (100000U)

void Validation_Log(const char *text)
{
    while (*text != '\0')
    {
        Uart_Result result = UART_RESULT_BUSY;

        for (uint32_t poll = 0U; (poll < TX_POLL_LIMIT) && (result == UART_RESULT_BUSY); ++poll)
        {
            result = Uart_TryWriteByte(Board_UartConfig.instance, (uint8_t)*text);
        }

        if (result != UART_RESULT_OK)
        {
            return;
        }

        ++text;
    }
}
