/**
 * @file timebase_osif_test.c
 * @brief Host 测试统一时间基准、信号量与 IRQ 状态恢复。
 * @note 替换 Timer 和 Interrupt，不模拟 MCU 寄存器或时钟精度。
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "interrupt.h"
#include "osif.h"
#include "timebase.h"
#include "timer.h"

static Timer_Callback tick;
static bool irq_mask;
static bool auto_tick;

/* 只支持测试使用的 0 号通道与 1 ms 周期。 */
bool Timer_Configure(uint8_t channel, uint32_t period_us, Timer_Callback callback)
{
    if ((channel != 0U) || (period_us != 1000U) || (callback == NULL))
    {
        return false;
    }

    tick = callback;

    return true;
}

bool Timer_Start(uint8_t channel)
{
    return (channel == 0U) && (tick != NULL);
}

uint32_t Interrupt_Lock(void)
{
    const uint32_t previous_state = irq_mask;

    irq_mask = true;

    return previous_state;
}

void Interrupt_Unlock(uint32_t state)
{
    irq_mask = state != 0U;

    /* 模拟解除屏蔽后发生一个定时器事件，仅用于推进超时测试。 */
    if (!irq_mask && auto_tick)
    {
        tick();
    }
}

bool Interrupt_CanWait(void)
{
    return !irq_mask;
}

int main(void)
{
    semaphore_t semaphore;

    /* 初始状态、无效通道、重复初始化和计数回绕。 */
    assert(!Timebase_IsReady());
    assert(!Timebase_Elapsed(0U, 0U));
    assert(!Timebase_Init(1U));
    assert(Timebase_Init(0U));
    assert(!Timebase_Init(0U));

    for (unsigned index = 0U; index < 5U; ++index)
    {
        tick();
    }

    assert(Timebase_NowMs() == 5U);
    assert(Timebase_Elapsed(UINT32_MAX - 4U, 10U));
    assert(!Timebase_Elapsed(UINT32_MAX - 4U, 11U));
    assert(OSIF_GetMilliseconds() == 5U);

    /* 信号量立即获取、空信号量有限等待。 */
    assert(OSIF_SemaCreate(&semaphore, 0U) == STATUS_SUCCESS);
    assert(OSIF_SemaWait(&semaphore, 0U) == STATUS_TIMEOUT);
    assert(OSIF_SemaPost(&semaphore) == STATUS_SUCCESS);
    assert(OSIF_SemaWait(&semaphore, 0U) == STATUS_SUCCESS);

    auto_tick = true;
    assert(OSIF_SemaWait(&semaphore, 3U) == STATUS_TIMEOUT);
    auto_tick = false;

    /* IRQ 屏蔽期间不允许阻塞，投递应恢复原始屏蔽状态。 */
    irq_mask = true;
    assert(OSIF_SemaWait(&semaphore, 3U) == STATUS_ERROR);
    assert(OSIF_SemaPost(&semaphore) == STATUS_SUCCESS && irq_mask);
    irq_mask = false;

    /* 饱和和空指针不能导致计数溢出或非法访问。 */
    assert(OSIF_SemaCreate(&semaphore, UINT8_MAX) == STATUS_SUCCESS);
    assert(OSIF_SemaPost(&semaphore) == STATUS_ERROR && semaphore == UINT8_MAX);
    assert(OSIF_SemaPost(NULL) == STATUS_ERROR);

    return 0;
}
