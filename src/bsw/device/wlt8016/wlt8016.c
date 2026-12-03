/**
 * @file wlt8016.c
 * @brief WLT8016 透传字节流的有界读写与部分传输处理。
 * @note 依据公开 WLT8016 Module Specification V1.2 §3.3、§4.1、§6。
 */

#include "wlt8016.h"

#include <stddef.h>

#include "interrupt.h"

/* 绑定后由本设备独占该 UART；状态仅在主循环访问。 */
static uint8_t bound_instance;
static bool bound;

bool Wlt8016_Init(uint8_t uart_instance)
{
    if (bound || !Interrupt_CanWait())
    {
        return false;
    }

    const Uart_Result status = Uart_TxStatus(uart_instance);

    /* BUSY 表示 UART 已初始化但仍有发送数据；等待调用方显式重试绑定。 */
    if (status != UART_RESULT_OK)
    {
        return false;
    }

    bound_instance = uart_instance;
    bound = true;

    return true;
}

Uart_Result Wlt8016_Write(const uint8_t *data, uint16_t size, uint16_t *written)
{
    if (written == NULL)
    {
        return UART_RESULT_INVALID;
    }

    *written = 0U;

    if (!bound || !Interrupt_CanWait() || (data == NULL) ||
        (size == 0U) || (size > WLT8016_MAX_CHUNK))
    {
        return UART_RESULT_INVALID;
    }

    /* 硬件暂不可写时立即返回，不自旋、不重复发送已写入的前缀。 */
    while (*written < size)
    {
        const Uart_Result result = Uart_TryWriteByte(bound_instance, data[*written]);

        if (result != UART_RESULT_OK)
        {
            return result;
        }

        ++(*written);
    }

    return UART_RESULT_OK;
}

Uart_Result Wlt8016_Read(uint8_t *data, uint16_t capacity, uint16_t *received)
{
    if (received == NULL)
    {
        return UART_RESULT_INVALID;
    }

    *received = 0U;

    if (!bound || !Interrupt_CanWait() || (data == NULL) ||
        (capacity == 0U) || (capacity > WLT8016_MAX_CHUNK))
    {
        return UART_RESULT_INVALID;
    }

    /* 使用临时字节，保证失败时不改写尚未接收的缓冲位置。 */
    while (*received < capacity)
    {
        uint8_t byte;
        const Uart_Result result = Uart_TryReadByte(bound_instance, &byte);

        if (result != UART_RESULT_OK)
        {
            return result;
        }

        data[*received] = byte;
        ++(*received);
    }

    return UART_RESULT_OK;
}

Uart_Result Wlt8016_TxStatus(void)
{
    if (!bound || !Interrupt_CanWait())
    {
        return UART_RESULT_INVALID;
    }

    return Uart_TxStatus(bound_instance);
}
