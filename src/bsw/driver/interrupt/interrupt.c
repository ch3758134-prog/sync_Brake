/**
 * @file interrupt.c
 * @brief 中断通道映射、NVIC 配置与 PRIMASK 临界区管理。
 */

#include "interrupt.h"

#include "device_registers.h"
#include "interrupt_manager.h"

/* 顺序必须与 Interrupt_Channel 一致。 */
static const IRQn_Type interrupt_irqs[] =
{
    GPIO_IRQn,
    pTMR0_IRQn
};

static bool IsValidChannel(Interrupt_Channel channel)
{
    return (unsigned)channel < (sizeof(interrupt_irqs) / sizeof(interrupt_irqs[0]));
}

bool Interrupt_Configure(Interrupt_Channel channel, uint8_t priority)
{
    if (!IsValidChannel(channel) || (priority >= (1U << __NVIC_PRIO_BITS)))
    {
        return false;
    }

    /* 先禁止 IRQ，避免在配置优先级期间响应遗留事件。 */
    INT_SYS_DisableIRQ(interrupt_irqs[channel]);
    INT_SYS_ClearPending(interrupt_irqs[channel]);
    INT_SYS_SetPriority(interrupt_irqs[channel], priority);

    return INT_SYS_GetPriority(interrupt_irqs[channel]) == priority;
}

void Interrupt_Enable(Interrupt_Channel channel)
{
    if (IsValidChannel(channel))
    {
        INT_SYS_EnableIRQ(interrupt_irqs[channel]);
    }
}

void Interrupt_Disable(Interrupt_Channel channel)
{
    if (IsValidChannel(channel))
    {
        INT_SYS_DisableIRQ(interrupt_irqs[channel]);
    }
}

uint32_t Interrupt_Lock(void)
{
    /* 必须保存之前的屏蔽状态，而不是在退出时无条件开中断。 */
    const uint32_t previous_state = __get_PRIMASK();

    __disable_irq();

    return previous_state;
}

void Interrupt_Unlock(uint32_t state)
{
    __set_PRIMASK(state);
}

bool Interrupt_CanWait(void)
{
    /* 裸机阻塞仅允许在线程模式且可屏蔽中断未被屏蔽时执行。 */
    return (__get_IPSR() == 0U) && (__get_PRIMASK() == 0U);
}
