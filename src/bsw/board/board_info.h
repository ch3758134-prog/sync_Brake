#ifndef BRAKESYNC_BOARD_INFO_H
#define BRAKESYNC_BOARD_INFO_H

#include <stdbool.h>
#include <stdint.h>

/* 启动时钟配置推算值（Hz），不是频率实测值。复位标志保持原始位图。 */
typedef struct
{
    uint32_t reset_flags;
    uint32_t core_hz;
    uint32_t fast_bus_hz;
    uint32_t slow_bus_hz;
    bool clock_valid;
} BoardInfo_Snapshot;

/* 仅主循环上下文调用；不清除复位标志、不改写时钟；out 不得为空。
 * 返回 false 表示参数无效或时钟无法解析，非硬件安全许可。 */
bool BoardInfo_Read(BoardInfo_Snapshot *out);

#endif
