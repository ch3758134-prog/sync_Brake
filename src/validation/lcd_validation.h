/**
 * @file lcd_validation.h
 * @brief 隔离台架 LCD 验证入口，不参与真实制动。
 */
#ifndef VALIDATION_LCD_H
#define VALIDATION_LCD_H

#include <stdbool.h>

/** @brief UART 初始化后输出有限等待的台架日志；不可从 ISR 调用。 */
void LcdValidation_Log(const char *text);

/** @brief LCD、背光、UART 就绪后初始化模拟页面。 */
bool LcdValidation_Init(void);

/** @brief 每次最多接收一个字符并发送一页；通信失败返回 false。 */
bool LcdValidation_Run(void);

#endif /* VALIDATION_LCD_H */
