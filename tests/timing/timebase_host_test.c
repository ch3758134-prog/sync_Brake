/**
 * @file timebase_host_test.c
 * @brief 实际Timebase服务与模拟硬件计数/IRQ独立推进回归。
 */
#include "timebase.h"
#include "timer.h"
#include "interrupt.h"

#include <assert.h>
#include <stdio.h>

static uint32_t count = 1000U;
static uint32_t mask;
static bool read_ok = true;
static Timer_Callback tick;

bool Timer_Configure(uint8_t channel, uint32_t period_us, Timer_Callback callback)
{
    assert(channel == 0U && period_us == 1000U);
    tick = callback;
    return true;
}

bool Timer_Start(uint8_t channel)
{
    return channel == 0U;
}

bool Timer_ReadCounter(uint8_t channel, uint32_t *out)
{
    assert(mask == 1U);

    if (!read_ok || (channel != 1U))
    {
        return false;
    }

    *out = count;
    return true;
}

uint32_t Interrupt_Lock(void)
{
    const uint32_t old = mask;
    mask = 1U;
    return old;
}

void Interrupt_Unlock(uint32_t state)
{
    mask = state;
}

int main(void)
{
    assert(Timebase_Init(0U));
    tick();
    assert(Timebase_NowMs() == 1U);
    assert(!Timebase_UseCounter(1U, 12000001U));
    assert(!Timebase_UseCounter(2U, 12000000U));
    assert(Timebase_UseCounter(1U, 12000000U));
    assert(!Timebase_UseCounter(1U, 12000000U));
    assert(Timebase_NowMs() == 1U);
    count -= 11999U;
    assert(Timebase_NowMs() == 1U);
    --count;
    assert(Timebase_NowMs() == 2U);
    count -= 69600U; /* 5.8ms期间仅一次IRQ。 */
    tick();
    assert(Timebase_NowMs() == 7U);
    assert(Timebase_IrqNowMs() == 2U);
    count -= 2400U;
    assert(Timebase_Elapsed(2U, 6U));
    assert(Timebase_NowMs() == 8U);
    mask = 1U;
    count -= 12000U;
    assert(Timebase_NowMs() == 9U && mask == 1U);
    mask = 0U;

    /* 跨多次硬件及毫秒回绕，每次读取间隔小于硬件完整周期。 */
    uint64_t total = 0U;
    for (unsigned i = 0U; i < 13000U; ++i)
    {
        count -= UINT32_C(4000000000);
        total += UINT32_C(4000000000);
        assert(Timebase_NowMs() == (uint32_t)(9U + total / 12000U));
    }

    const uint32_t previous = Timebase_NowMs();
    read_ok = false;
    assert(Timebase_NowMs() == previous && !Timebase_IsReady());
    read_ok = true;
    count -= 12000U;
    assert(Timebase_NowMs() == previous && !Timebase_Elapsed(previous, 0U));
    puts("PASS: monotonic timebase");
    return 0;
}
