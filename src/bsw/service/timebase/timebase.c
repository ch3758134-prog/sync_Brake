#include "timebase.h"
#include "timer.h"
static volatile uint32_t ticks;
static bool ready;
static void Tick(void) { ++ticks; }
bool Timebase_Init(uint8_t channel)
{
    if (ready || !Timer_Configure(channel, 1000U, Tick)) { return false; }
    ticks = 0U;
    ready = Timer_Start(channel);
    return ready;
}
bool Timebase_IsReady(void) { return ready; }
uint32_t Timebase_NowMs(void) { return ticks; }
bool Timebase_Elapsed(uint32_t start, uint32_t duration) { return ready && (uint32_t)(ticks - start) >= duration; }
