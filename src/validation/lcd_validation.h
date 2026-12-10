/**
 * @file lcd_validation.h
 * @brief 隔离台架 LCD 验证入口，不参与真实制动。
 */
#ifndef VALIDATION_LCD_H
#define VALIDATION_LCD_H

#include <stdbool.h>

#include "acceleration.h"
#include "lcd_ui.h"

/** @brief LCD、背光、UART 就绪后初始化真实参数快照的台架页面。 */
bool LcdValidation_Init(void);

/** @brief 每次最多接收一个字符并发送一页；通信失败返回 false。 */
bool LcdValidation_Run(const Acceleration_State *acceleration);

/** @brief 统一逻辑操作入口；未来实体按键适配调用，单主循环。 */
bool LcdValidation_OnAction(LcdUi_Action action);

#endif /* VALIDATION_LCD_H */
