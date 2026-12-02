#include "board_info.h"

#include <stddef.h>
#include "clock_manager.h"
#include "rcu_driver.h"

bool BoardInfo_Read(BoardInfo_Snapshot *out)
{
    status_t core_status;
    status_t fast_status;
    status_t slow_status;

    if (out == NULL)
    {
        return false;
    }

    out->reset_flags = RCU_DRV_GetResetReasonRawValue();
    out->core_hz = UINT32_C(0);
    out->fast_bus_hz = UINT32_C(0);
    out->slow_bus_hz = UINT32_C(0);

    /* SDK 根据时钟源和分频寄存器推算频率，不修改时钟树。
     * 外部晶振频率若未配置，SDK 可能返回零；不得当成有效值。 */
    core_status = CLOCK_SYS_GetFreq(CORE_CLK, &out->core_hz);
    fast_status = CLOCK_SYS_GetFreq(FAST_BUS_CLK, &out->fast_bus_hz);
    slow_status = CLOCK_SYS_GetFreq(SLOW_BUS_CLK, &out->slow_bus_hz);
    out->clock_valid = (core_status == STATUS_SUCCESS) &&
                       (fast_status == STATUS_SUCCESS) &&
                       (slow_status == STATUS_SUCCESS) &&
                       (out->core_hz != UINT32_C(0)) &&
                       (out->fast_bus_hz != UINT32_C(0)) &&
                       (out->slow_bus_hz != UINT32_C(0));
    return out->clock_valid;
}
