#include "reset.h"
#include "rcu_driver.h"
uint32_t Reset_ReadCause(void) { return RCU_DRV_GetResetReasonRawValue(); }
