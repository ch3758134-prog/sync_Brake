/**
 * @file board_info.c
 * @brief 汇总复位原因与时钟状态，提供启动观测快照。
 */

#include "board_info.h"

#include <stddef.h>

#include "bs_clock.h"
#include "reset.h"

bool BoardInfo_Read(BoardInfo_Snapshot *out)
{
    Clock_Frequencies frequencies;

    if (out == NULL)
    {
        return false;
    }

    out->reset_flags = Reset_ReadCause();
    out->clock_valid = Clock_Read(&frequencies);
    out->core_hz = frequencies.core_hz;
    out->fast_bus_hz = frequencies.fast_hz;
    out->slow_bus_hz = frequencies.slow_hz;

    return out->clock_valid;
}
