/**
 * @file board_info.h
 * @brief 板级启动时钟与复位信息快照。
 */
#ifndef BRAKESYNC_BOARD_INFO_H
#define BRAKESYNC_BOARD_INFO_H

#include <stdbool.h>
#include <stdint.h>

/* 频率单位 Hz，为 SDK 推算值而非实测值。 */
typedef struct
{
    uint32_t reset_flags;
    uint32_t core_hz;
    uint32_t fast_bus_hz;
    uint32_t slow_bus_hz;
    bool clock_valid;
} BoardInfo_Snapshot;

/**
 * @brief 读取复位原因及当前时钟配置快照。
 * @param[out] out 输出快照，不能为空。
 * @return true 表示时钟读取有效；false 表示参数或时钟读取异常。
 * @note 主循环上下文使用；不清除复位标志、不更改时钟，也不提供安全许可。
 */
bool BoardInfo_Read(BoardInfo_Snapshot *out);

#endif /* BRAKESYNC_BOARD_INFO_H */
