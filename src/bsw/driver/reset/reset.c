/**
 * @file reset.c
 * @brief 通过官方 RCU 驱动读取原始复位原因。
 */

#include "reset.h"

#include "rcu_driver.h"

uint32_t Reset_ReadCause(void)
{
    /* 保留复位证据，读取时不主动清除标志。 */
    return RCU_DRV_GetResetReasonRawValue();
}
