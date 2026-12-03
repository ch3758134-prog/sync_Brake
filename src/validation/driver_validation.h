/**
 * @file driver_validation.h
 * @brief W1 基础驱动专项实板验证入口。
 */
#ifndef DRIVER_VALIDATION_H
#define DRIVER_VALIDATION_H

#include <stdbool.h>

/**
 * @brief 执行一次 Interrupt、Timer、Timebase、OSIF 专项测试。
 * @return true 表示所有软件判据通过且测试通道已停止。
 * @note Board_Init 成功后在主循环上下文调用一次；仅用于隔离功率 EVB。
 *       依赖时间基准和 IRQ；不是独立故障监督或产品安全许可。
 */
bool DriverValidation_Run(void);

#endif /* DRIVER_VALIDATION_H */
