/**
 * @file w1_validation.h
 * @brief W1 基础运行环境的 EVB 非功率验证接口，不属于正式产品业务。
 */
#ifndef W1_VALIDATION_H
#define W1_VALIDATION_H

#include <stdbool.h>

/** @brief 时间基准就绪后运行 SDK OSIF 延时及信号量自检；未就绪返回 false。 */
bool W1Validation_CheckOsif(void);

/**
 * @brief 初始化 LED/按键验证状态并显示正常启动状态。
 * @return true 表示 LED 状态写入成功；false 表示失败。
 * @note Board_Init 及 OSIF 自检成功后调用；重新初始化将清除验证状态及旧 IRQ 证据。
 */
bool W1Validation_Init(void);

/**
 * @brief 执行一轮非阻塞 LED/按键验证。
 * @return true 表示本轮成功；false 表示未就绪、输入或 LED 写入失败。
 * @note 失败后停止接受任务调用，直到显式重新初始化；main 当前选择停驻。
 *       主循环调用；仅用于 EVB，不驱动实际制动执行电路。
 */
bool W1Validation_Task(void);

#endif /* W1_VALIDATION_H */
