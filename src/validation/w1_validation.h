/**
 * @file w1_validation.h
 * @brief W1 基础运行环境的 EVB 非功率验证接口，不属于正式产品业务。
 */
#ifndef BRAKESYNC_W1_VALIDATION_H
#define BRAKESYNC_W1_VALIDATION_H

#include <stdbool.h>

/** @brief 运行 SDK OSIF 延时与信号量自检，返回是否全部通过。 */
bool W1Validation_CheckOsif(void);

/**
 * @brief 初始化 LED/按键验证状态并显示正常启动状态。
 * @return true 表示 LED 状态写入成功；false 表示失败。
 * @note Board_Init 及 OSIF 自检均成功后调用一次。
 */
bool W1Validation_Init(void);

/**
 * @brief 执行一轮非阻塞 LED/按键验证。
 * @return true 表示本轮成功；false 表示输入或 LED 写入失败。
 * @note 主循环调用；仅用于 EVB，不驱动实际制动执行电路。
 */
bool W1Validation_Task(void);

#endif /* BRAKESYNC_W1_VALIDATION_H */
