/**
 * @file uart.h
 * @brief UART 字节流驱动接口，不暴露厂商 SDK 类型。
 */
#ifndef BSW_DRIVER_UART_H
#define BSW_DRIVER_UART_H

#include <stdbool.h>
#include <stdint.h>

#include "gpio.h"

typedef enum
{
    UART_RESULT_OK,
    UART_RESULT_BUSY,
    UART_RESULT_INVALID,
    UART_RESULT_OVERRUN,
    UART_RESULT_FRAMING,
    UART_RESULT_NOISE,
    UART_RESULT_PARITY
} Uart_Result;

typedef enum
{
    UART_PARITY_NONE,
    UART_PARITY_EVEN_BIT,
    UART_PARITY_ODD_BIT
} Uart_Parity;

/* 板级配置负责保证引脚复用有效、资源独占且与其他模块不冲突。 */
typedef struct
{
    Gpio_Port port;
    uint8_t pin;
    uint8_t mux;
} Uart_Pin;

typedef struct
{
    uint8_t instance;
    Uart_Pin tx;
    Uart_Pin rx;
    uint32_t baud_rate;
    uint8_t data_bits;    /* 当前支持 7 或 8 位数据。 */
    uint8_t stop_bits;    /* 1 或 2 位停止位。 */
    Uart_Parity parity;
} Uart_Config;

/**
 * @brief 初始化一个 UART 实例，持续开启接收与发送通路。
 * @note Clock_Init 成功后、主循环启动阶段调用；波特率 9600～1000000。
 *       启动失败后不重试该实例，需复位；SDK 初始化可能阻塞。
 * @return true 表示初始化及配置检查通过。
 */
bool Uart_Init(const Uart_Config *config);

/**
 * @brief 尝试写入一个字节，不等待发送完成。
 * @return OK 表示数据已写入硬件；BUSY 表示暂不可写；INVALID 表示实例未就绪。
 * @note 仅主循环调用，每个实例由唯一调用方管理；不持有调用方缓冲区。
 */
Uart_Result Uart_TryWriteByte(uint8_t instance, uint8_t data);

/**
 * @brief 尝试读取一个字节，不等待数据到达。
 * @return OK 表示取得数据；BUSY 表示暂无数据；其他值表示参数或接收错误。
 * @note 仅主循环调用；非 OK 不更新输出。错误时丢弃当前可读字节并清除错误标志。
 */
Uart_Result Uart_TryReadByte(uint8_t instance, uint8_t *data);

/**
 * @brief 查询发送是否完全结束，包括移位寄存器。
 * @return OK 表示空闲；BUSY 表示尚未结束；INVALID 表示实例未就绪。
 */
Uart_Result Uart_TxStatus(uint8_t instance);

#endif /* BSW_DRIVER_UART_H */
