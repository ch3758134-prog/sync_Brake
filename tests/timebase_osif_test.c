/* Host 测试：替换计时器与中断，不模拟 MCU 寄存器。 */
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "timebase.h"
#include "timer.h"
#include "interrupt.h"
#include "osif.h"
static Timer_Callback tick;
static bool irq_mask;
static bool auto_tick;
bool Timer_Configure(uint8_t c, uint32_t us, Timer_Callback cb) { if (c != 0U || us != 1000U || cb == NULL) return false; tick = cb; return true; }
bool Timer_Start(uint8_t c) { return c == 0U && tick != NULL; }
uint32_t Interrupt_Lock(void) { uint32_t old = irq_mask; irq_mask = true; return old; }
void Interrupt_Unlock(uint32_t old) { irq_mask = old != 0U; if (!irq_mask && auto_tick) tick(); }
bool Interrupt_CanWait(void) { return !irq_mask; }
int main(void)
{
    assert(!Timebase_IsReady());
    assert(!Timebase_Elapsed(0U, 0U));
    assert(!Timebase_Init(1U));
    assert(Timebase_Init(0U));
    assert(!Timebase_Init(0U));
    for (unsigned i = 0; i < 5U; ++i) tick();
    assert(Timebase_NowMs() == 5U);
    assert(Timebase_Elapsed(UINT32_MAX - 4U, 10U));
    assert(!Timebase_Elapsed(UINT32_MAX - 4U, 11U));
    assert(OSIF_GetMilliseconds() == 5U);
    semaphore_t sem;
    assert(OSIF_SemaCreate(&sem, 0U) == STATUS_SUCCESS);
    assert(OSIF_SemaWait(&sem, 0U) == STATUS_TIMEOUT);
    assert(OSIF_SemaPost(&sem) == STATUS_SUCCESS);
    assert(OSIF_SemaWait(&sem, 0U) == STATUS_SUCCESS);
    auto_tick = true;
    assert(OSIF_SemaWait(&sem, 3U) == STATUS_TIMEOUT);
    auto_tick = false;
    irq_mask = true;
    assert(OSIF_SemaWait(&sem, 3U) == STATUS_ERROR);
    assert(OSIF_SemaPost(&sem) == STATUS_SUCCESS && irq_mask);
    irq_mask = false;
    assert(OSIF_SemaCreate(&sem, UINT8_MAX) == STATUS_SUCCESS);
    assert(OSIF_SemaPost(&sem) == STATUS_ERROR && sem == UINT8_MAX);
    assert(OSIF_SemaPost(NULL) == STATUS_ERROR);
    return 0;
}
