/**
 * @file reset.h
 * @brief MCU 复位原因观测接口。
 */
#ifndef BRAKESYNC_RESET_H
#define BRAKESYNC_RESET_H

#include <stdint.h>

/**
 * @brief 读取原始复位原因位图。
 * @return 厂商定义的复位原因原始值。
 * @note 不清除标志；原始位图尚未转换为跨平台复位原因枚举。
 */
uint32_t Reset_ReadCause(void);

#endif /* BRAKESYNC_RESET_H */
