#include "interrupt.h"
#include "device_registers.h"
#include "interrupt_manager.h"
static const IRQn_Type irqs[] = { GPIO_IRQn, pTMR0_IRQn };
static bool Valid(Interrupt_Channel c) { return (unsigned)c < sizeof(irqs)/sizeof(irqs[0]); }
bool Interrupt_Configure(Interrupt_Channel c, uint8_t priority)
{
    if (!Valid(c) || priority >= (1U << __NVIC_PRIO_BITS)) { return false; }
    INT_SYS_DisableIRQ(irqs[c]);
    INT_SYS_ClearPending(irqs[c]);
    INT_SYS_SetPriority(irqs[c], priority);
    return INT_SYS_GetPriority(irqs[c]) == priority;
}
void Interrupt_Enable(Interrupt_Channel c) { if (Valid(c)) { INT_SYS_EnableIRQ(irqs[c]); } }
void Interrupt_Disable(Interrupt_Channel c) { if (Valid(c)) { INT_SYS_DisableIRQ(irqs[c]); } }
uint32_t Interrupt_Lock(void) { uint32_t state = __get_PRIMASK(); __disable_irq(); return state; }
void Interrupt_Unlock(uint32_t state) { __set_PRIMASK(state); }
bool Interrupt_CanWait(void) { return (__get_IPSR() == 0U) && (__get_PRIMASK() == 0U); }
