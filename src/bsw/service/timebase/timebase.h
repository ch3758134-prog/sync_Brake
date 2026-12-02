#ifndef BRAKESYNC_TIMEBASE_H
#define BRAKESYNC_TIMEBASE_H
#include <stdbool.h>
#include <stdint.h>
/* 通道专用于 1ms 时间基准，不再由其他模块配置。 */
bool Timebase_Init(uint8_t timer_channel);
bool Timebase_IsReady(void);
uint32_t Timebase_NowMs(void);
bool Timebase_Elapsed(uint32_t start_ms, uint32_t duration_ms);
#endif
