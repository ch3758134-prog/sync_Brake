/**
 * @file validation_log.h
 * @brief UART 台架日志接口，单主循环拥有发送通道。
 */
#ifndef VALIDATION_LOG_H
#define VALIDATION_LOG_H

#include <stdint.h>

/** @brief 启动阶段有限等待；切换运行模式后复制文本入队，不阻塞等待 UART。 */
void Validation_Log(const char *text);

/** @brief 启动结束后一次性启用异步队列，不允许 ISR 调用。 */
void Validation_LogStartAsync(void);

/** @brief 每轮最多尝试发送8字节，BUSY立即返回；不等待发送完成。 */
void Validation_LogRun(void);

/** @brief 累计丢弃事件数（饱和），包括队列不足和发送错误。 */
uint32_t Validation_LogDropped(void);

#endif /* VALIDATION_LOG_H */
