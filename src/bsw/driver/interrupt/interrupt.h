#ifndef BRAKESYNC_INTERRUPT_H
#define BRAKESYNC_INTERRUPT_H
#include <stdbool.h>
#include <stdint.h>
typedef enum { INTERRUPT_GPIO, INTERRUPT_PTMR } Interrupt_Channel;
/* 初始化上下文使用；先禁用并清除挂起，再配置优先级。 */
bool Interrupt_Configure(Interrupt_Channel channel, uint8_t priority);
void Interrupt_Enable(Interrupt_Channel channel);
void Interrupt_Disable(Interrupt_Channel channel);
/* 保留原 PRIMASK，支持嵌套；必须成对使用。 */
uint32_t Interrupt_Lock(void);
void Interrupt_Unlock(uint32_t state);
bool Interrupt_CanWait(void);
#endif
