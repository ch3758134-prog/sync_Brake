#include "board_info.h"
#include "bs_clock.h"
#include "reset.h"
#include <stddef.h>
bool BoardInfo_Read(BoardInfo_Snapshot *out)
{
    if (out == NULL) { return false; }
    Clock_Frequencies f;
    out->reset_flags = Reset_ReadCause();
    out->clock_valid = Clock_Read(&f);
    out->core_hz = f.core_hz;
    out->fast_bus_hz = f.fast_hz;
    out->slow_bus_hz = f.slow_hz;
    return out->clock_valid;
}
