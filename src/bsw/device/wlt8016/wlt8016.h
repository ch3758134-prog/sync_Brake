/**
 * @file wlt8016.h
 * @brief WLT8016 UART 透传设备接口，不包含产品报文协议。
 */
#ifndef BSW_DEVICE_WLT8016_H
#define BSW_DEVICE_WLT8016_H

#include <stdbool.h>
#include <stdint.h>

#include "uart.h"

/* 单次调用最多访问 64 字节，限制轮询工作量；不是 BLE 包长或 MTU。 */
#define WLT8016_MAX_CHUNK (64U)

/**
 * @brief 绑定已经初始化的专用 UART，仅检查 MCU 本地接口就绪。
 * @note 单模块、主循环唯一调用方。板级须确认模块已供电并处于透传模式，
 *       UART 使用与模块一致的 8 位数据格式及通信参数，不使用硬件流控。
 *       绑定成功不表示模块在线、BLE 已连接或已通过身份认证。
 *       绑定后禁止其他模块直接读写该 UART；重复绑定返回 false。
 */
bool Wlt8016_Init(uint8_t uart_instance);

/**
 * @brief 尝试发送 1～WLT8016_MAX_CHUNK 字节，不等待硬件或无线链路。
 * @param[in] data 发送缓冲。
 * @param[in] size 本次希望发送的字节数。
 * @param[out] written 已写入本地 UART 的前缀字节数，非空时始终更新。
 * @return OK 表示本次请求全部写入；BUSY 表示部分或零字节写入；
 *         INVALID 表示参数无效或本地 UART 未就绪；其他值为 UART 错误。
 * @note 主循环调用；不持有缓冲。调用方只能从未发送的后缀继续。
 *       任何结果均不表示远端已收到。缓冲与计数输出不得重叠。
 */
Uart_Result Wlt8016_Write(const uint8_t *data, uint16_t size, uint16_t *written);

/**
 * @brief 尝试读取 1～WLT8016_MAX_CHUNK 字节，不等待后续数据。
 * @param[out] data 接收缓冲。
 * @param[in] capacity 本次读取上限。
 * @param[out] received 已读取的前缀字节数，非空时始终更新。
 * @return OK 表示达到上限；BUSY 表示当前数据不足；INVALID 表示参数
 *         或本地 UART 无效；其他值为 UART 接收错误，表示流可能不连续。
 * @note 主循环调用；只修改已读取的前缀，不持有缓冲。
 *       通信错误时上层必须丢弃未完成报文并重新同步，不得使用残缺命令。
 *       缓冲与计数输出不得重叠；一次读取不对应一个 BLE 数据包。
 */
Uart_Result Wlt8016_Read(uint8_t *data, uint16_t capacity, uint16_t *received);

/** @brief 查询本地 UART 发送完成状态；不表示蓝牙发送或远端接收完成。 */
Uart_Result Wlt8016_TxStatus(void);

#endif /* BSW_DEVICE_WLT8016_H */
