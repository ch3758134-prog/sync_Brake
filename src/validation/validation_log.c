/**
 * @file validation_log.c
 * @brief 台架 UART 日志；启动阶段有限等待，运行阶段有界队列轮询发送。
 */

#include "validation_log.h"

#include <stddef.h>

#include "board_cfg.h"

#define TX_POLL_LIMIT (100000U)
#define QUEUE_SIZE    (1024U)
#define TX_BUDGET     (8U)

/* 唯一主循环生产/消费；不在 ISR 访问。运行期不等待 UART 空闲。 */
static uint8_t queue[QUEUE_SIZE];
static uint16_t head;
static uint16_t tail;
static uint16_t used;
static uint32_t dropped;
static bool asynchronous;

static void CountDrop(void)
{
    if (dropped < UINT32_MAX)
    {
        ++dropped;
    }
}

static void SendStartup(const char *text)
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
            CountDrop();
            return;
        }

        ++text;
    }
}

void Validation_LogStartAsync(void)
{
    asynchronous = true;
}

void Validation_Log(const char *text)
{
    if (text == NULL)
    {
        CountDrop();
        return;
    }

    if (!asynchronous)
    {
        SendStartup(text);
        return;
    }

    /* 一次调用整段入队或整段丢弃，不保存调用方栈地址；扫描长度有上限。 */
    const uint16_t available = (uint16_t)(QUEUE_SIZE - used);
    uint16_t length = 0U;

    while ((length < available) && (text[length] != '\0'))
    {
        ++length;
    }

    if (text[length] != '\0')
    {
        CountDrop();
        return;
    }

    for (uint16_t index = 0U; index < length; ++index)
    {
        queue[head] = (uint8_t)text[index];
        head = (uint16_t)((head + 1U) % QUEUE_SIZE);
    }

    used += length;
}

void Validation_LogRun(void)
{
    for (uint8_t count = 0U; (count < TX_BUDGET) && (used != 0U); ++count)
    {
        const Uart_Result result = Uart_TryWriteByte(Board_UartConfig.instance, queue[tail]);

        if (result == UART_RESULT_BUSY)
        {
            break;
        }

        if (result != UART_RESULT_OK)
        {
            /* 硬件不可用时丢弃积压，不持续重试或占用采样任务。 */
            used = 0U;
            tail = head;
            CountDrop();
            break;
        }

        tail = (uint16_t)((tail + 1U) % QUEUE_SIZE);
        --used;
    }
}

uint32_t Validation_LogDropped(void)
{
    return dropped;
}
