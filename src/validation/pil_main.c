/**
 * @file pil_main.c
 * @brief 专用处理器在环入口；仅时钟、UART、时基，无功率、NVM或产品运行路径。
 */

#include "board_cfg.h"
#include "sim_link.h"
#include "timebase.h"
#include "timer.h"

static SimLink_State state;
static uint8_t input[SIM_INPUT_BYTES];
static uint8_t output[SIM_OUTPUT_BYTES];

int main(void)
{
    if (!Clock_Init(&Board_ClockConfig) || !Uart_Init(&Board_UartConfig) ||
        !Timer_Init(BOARD_TIMER_PRIORITY) || !Timebase_Init(BOARD_TIMEBASE_CHANNEL))
    {
        for (;;)
        {
        }
    }

    SimLink_Reset(&state);
    uint8_t received = 0U;
    uint8_t sent = SIM_OUTPUT_BYTES;
    uint32_t last_rx = Timebase_NowMs();

    for (;;)
    {
        const uint32_t now = Timebase_NowMs();

        if ((now - last_rx) >= 200U)
        {
            if ((received != 0U) || state.initialized)
            {
                SimLink_Reset(&state);
                received = 0U;
            }
        }

        if (sent < SIM_OUTPUT_BYTES)
        {
            const Uart_Result tx = Uart_TryWriteByte(Board_UartConfig.instance, output[sent]);

            if (tx == UART_RESULT_OK)
            {
                ++sent;
            }
            else if (tx != UART_RESULT_BUSY)
            {
                sent = SIM_OUTPUT_BYTES;
                SimLink_Reset(&state);
            }

            continue;
        }

        uint8_t byte;
        const Uart_Result rx = Uart_TryReadByte(Board_UartConfig.instance, &byte);

        if (rx == UART_RESULT_BUSY)
        {
            continue;
        }

        if (rx != UART_RESULT_OK)
        {
            received = 0U;
            SimLink_Reset(&state);
            continue;
        }

        last_rx = now;

        if ((received == 0U) && (byte != 0xA5U))
        {
            continue;
        }

        if ((received == 1U) && (byte != 0x5AU))
        {
            received = (byte == 0xA5U) ? 1U : 0U;
            continue;
        }

        input[received] = byte;
        ++received;

        if (received == SIM_INPUT_BYTES)
        {
            const uint32_t start = Timebase_NowMs();
            SimLink_Process(&state, input, output);
            const uint32_t elapsed = Timebase_NowMs() - start;
            const uint16_t duration = (elapsed > 65535U) ? 65535U : (uint16_t)elapsed;
            output[36] = (uint8_t)duration;
            output[37] = (uint8_t)(duration >> 8U);
            const uint16_t crc = SimLink_Crc(output, 38U);
            output[38] = (uint8_t)crc;
            output[39] = (uint8_t)(crc >> 8U);
            received = 0U;
            sent = 0U;
        }
    }
}
