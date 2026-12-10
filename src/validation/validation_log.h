/**
 * @file validation_log.h
 * @brief UART 台架日志接口。
 */
#ifndef VALIDATION_LOG_H
#define VALIDATION_LOG_H

/** @brief UART 初始化后输出有限等待的文本，失败时停止本条发送；不可在 ISR 调用。 */
void Validation_Log(const char *text);

#endif /* VALIDATION_LOG_H */
