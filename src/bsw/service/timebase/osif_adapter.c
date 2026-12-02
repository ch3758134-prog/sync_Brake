/* SDK OSIF 裸机适配：仅主循环阻塞，ISR 允许投递信号量。
 * 不编译原 osif_baremetal.c，禁止其再次配置 SysTick。 */
#include "osif.h"
#include "timebase.h"
#include "interrupt.h"
#include <stddef.h>
static bool CanWait(void) { return Timebase_IsReady() && Interrupt_CanWait(); }
uint32_t OSIF_GetMilliseconds(void) { return Timebase_NowMs(); }
void OSIF_TimeDelay(const uint32_t delay)
{
    if (delay == 0U) { return; }
    /* void 接口不能返回错误；误用时停驻，不伪造已完成的延时。 */
    if (!CanWait()) { for (;;) {} }
    const uint32_t start = Timebase_NowMs();
    while (!Timebase_Elapsed(start, delay)) {}
}
/* 裸机单执行上下文：与原 SDK mutex 空操作契约一致，不用于 ISR。 */
status_t OSIF_MutexLock(const mutex_t *const p, const uint32_t timeout)
{ (void)timeout; return (p != NULL && Interrupt_CanWait()) ? STATUS_SUCCESS : STATUS_ERROR; }
status_t OSIF_MutexUnlock(const mutex_t *const p) { return (p != NULL && Interrupt_CanWait()) ? STATUS_SUCCESS : STATUS_ERROR; }
status_t OSIF_MutexCreate(mutex_t *const p) { if (p == NULL) { return STATUS_ERROR; } *p = 0U; return STATUS_SUCCESS; }
status_t OSIF_MutexDestroy(const mutex_t *const p) { return p != NULL ? STATUS_SUCCESS : STATUS_ERROR; }
status_t OSIF_SemaWait(semaphore_t *const p, const uint32_t timeout)
{
    if (p == NULL || (timeout != 0U && !CanWait())) { return STATUS_ERROR; }
    const uint32_t start = Timebase_NowMs();
    for (;;) {
        const uint32_t state = Interrupt_Lock();
        if (*p != 0U) { --(*p); Interrupt_Unlock(state); return STATUS_SUCCESS; }
        Interrupt_Unlock(state);
        if (timeout == 0U || (timeout != OSIF_WAIT_FOREVER && Timebase_Elapsed(start, timeout))) { return STATUS_TIMEOUT; }
    }
}
status_t OSIF_SemaPost(semaphore_t *const p)
{
    if (p == NULL) { return STATUS_ERROR; }
    const uint32_t state = Interrupt_Lock();
    const bool ok = *p < UINT8_MAX;
    if (ok) { ++(*p); }
    Interrupt_Unlock(state);
    return ok ? STATUS_SUCCESS : STATUS_ERROR;
}
status_t OSIF_SemaCreate(semaphore_t *const p, const uint8_t value)
{ if (p == NULL) { return STATUS_ERROR; } *p = value; return STATUS_SUCCESS; }
status_t OSIF_SemaDestroy(const semaphore_t *const p) { return p != NULL ? STATUS_SUCCESS : STATUS_ERROR; }
