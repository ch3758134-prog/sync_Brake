/**
 * @file timebase.c
 * @brief 基于独占 pTMR 通道的毫秒计数与时间差判断。
 */

#include "timebase.h"

#include "timer.h"

#define TIMEBASE_PERIOD_US (1000U)

/* ISR 唯一写入，主循环读取对齐的 32 位计数；自然回绕。 */
static volatile uint32_t ticks;
static bool ready;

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

uint32_t Timebase_NowMs(void)
{
    return ticks;
}

bool Timebase_Elapsed(uint32_t start_ms, uint32_t duration_ms)
{
    /* 无符号减法允许单次计数回绕，调用方须满足头文件的时间约束。 */
    return ready && ((uint32_t)(ticks - start_ms) >= duration_ms);
}
