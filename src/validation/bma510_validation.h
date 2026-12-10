/**
 * @file bma510_validation.h
 * @brief BMA510 累计联调入口，仅发布台架诊断状态。
 */
#ifndef VALIDATION_BMA510_H
#define VALIDATION_BMA510_H

typedef enum
{
    BMA510_VALIDATION_WAITING,
    BMA510_VALIDATION_VALID,
    BMA510_VALIDATION_FAULT
} Bma510Validation_State;

/** @brief Timebase、UART 就绪后初始化 I2C1 及传感器；失败不阻塞 LCD 后续运行。 */
void Bma510Validation_Init(void);

/** @brief 主循环轮询数据就绪、健康及低频日志；不向制动业务发布数据。 */
Bma510Validation_State Bma510Validation_Run(void);

#endif /* VALIDATION_BMA510_H */
