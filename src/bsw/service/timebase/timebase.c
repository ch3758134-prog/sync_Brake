/**
 * @file timebase.c
 * @brief 基于独占 pTMR 通道的毫秒计数与时间差判断。
 */

#include "timebase.h"

#include "timer.h"
#include "interrupt.h"

#define TIMEBASE_PERIOD_US (1000U)

/* ISR 唯一写入，主循环读取对齐的 32 位计数；自然回绕。 */
static volatile uint32_t ticks;
static bool ready;
static bool counter_mode;
static uint8_t counter_channel;
static uint32_t counts_per_ms;
static uint32_t previous_count;
static uint32_t remainder;
static uint32_t monotonic_ms;

/** @brief 每个定时器事件累加一个毫秒 tick，不在 ISR 内执行其他工作。 */
static void Tick(void)
{
    ++ticks;
}

bool Timebase_Init(uint8_t timer_channel)
{
    if (ready || !Timer_Configure(timer_channel, TIMEBASE_PERIOD_US, Tick))
    {
        return false;
    }

    ticks = 0U;
    ready = Timer_Start(timer_channel);

    return ready;
}

bool Timebase_IsReady(void)
{
    return ready;
}

bool Timebase_UseCounter(uint8_t channel, uint32_t frequency_hz)
{
    if (!ready || counter_mode || (frequency_hz < 1000U) || ((frequency_hz % 1000U) != 0U))
    {
        return false;
    }

    const uint32_t lock = Interrupt_Lock();
    const bool valid = Timer_ReadCounter(channel, &previous_count);

    if (valid)
    {
        counter_channel = channel;
        counts_per_ms = frequency_hz / 1000U;
        monotonic_ms = ticks;
        remainder = 0U;
        counter_mode = true;
    }

    Interrupt_Unlock(lock);
    return valid;
}

uint32_t Timebase_IrqNowMs(void)
{
    return ticks;
}

uint32_t Timebase_NowMs(void)
{
    if (!counter_mode)
    {
        return ticks;
    }

    const uint32_t lock = Interrupt_Lock();
    uint32_t current;

    if (ready && Timer_ReadCounter(counter_channel, &current))
    {
        const uint32_t delta = previous_count - current;
        previous_count = current;

        /* 短间隔不做除法；长间隔先分解，避免计数加余数溢出。 */
        if (delta < counts_per_ms - remainder)
        {
            remainder += delta;
        }
        else
        {
            monotonic_ms += delta / counts_per_ms;
            remainder += delta % counts_per_ms;

            if (remainder >= counts_per_ms)
            {
                remainder -= counts_per_ms;
                ++monotonic_ms;
            }
        }
    }
    else
    {
        /* 读失败锁存，禁止切回落后的IRQ时基。 */
        ready = false;
    }

    const uint32_t now = monotonic_ms;
    Interrupt_Unlock(lock);
    return now;
}

bool Timebase_Elapsed(uint32_t start_ms, uint32_t duration_ms)
{
    /* 无符号减法允许单次计数回绕，调用方须满足头文件的时间约束。 */
    const uint32_t now = Timebase_NowMs();
    return ready && ((uint32_t)(now - start_ms) >= duration_ms);
}
