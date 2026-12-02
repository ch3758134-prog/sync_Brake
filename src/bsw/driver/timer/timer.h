#ifndef BRAKESYNC_TIMER_H
#define BRAKESYNC_TIMER_H
#include <stdbool.h>
#include <stdint.h>
typedef void (*Timer_Callback)(void);
/* pTMR0 四通道；仅在主循环且通道停止时配置。回调在 ISR 执行。 */
bool Timer_Init(uint8_t priority);
bool Timer_Configure(uint8_t channel, uint32_t period_us, Timer_Callback callback);
bool Timer_Start(uint8_t channel);
bool Timer_Stop(uint8_t channel);
#endif
