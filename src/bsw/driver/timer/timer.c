#include "timer.h"
#include "bs_clock.h"
#include "interrupt.h"
#include "ptmr_driver.h"
#include <stddef.h>
static Timer_Callback volatile callbacks[pTMR_CH_COUNT];
static volatile bool running[pTMR_CH_COUNT];
static bool initialized;
void pTMR0_IRQHandler(void);
bool Timer_Init(uint8_t priority)
{
    if (initialized || !Clock_EnablePeripheral(CLOCK_PERIPHERAL_PTMR) ||
        !Interrupt_Configure(INTERRUPT_PTMR, priority)) { return false; }
    ptmr_user_config_t config;
    pTMR_DRV_GetDefaultConfig(&config);
    pTMR_DRV_Init(0U, &config);
    /* SDK Reset 循环按 IRQ 数而非通道数；显式清理全部通道。 */
    for (uint8_t c = 0U; c < pTMR_CH_COUNT; ++c) {
        pTMR_DRV_StopTimerChannels(0U, c);
        pTMR_DRV_DisableTimerChannelInterrupt(0U, c);
        pTMR_DRV_ClearInterruptFlagTimerChannels(0U, c);
    }
    initialized = true;
    return true;
}
bool Timer_Configure(uint8_t c, uint32_t period_us, Timer_Callback callback)
{
    Clock_Frequencies f;
    if (!initialized || c >= pTMR_CH_COUNT || running[c] || callback == NULL ||
        period_us == 0U || !Clock_Read(&f)) { return false; }
    const uint64_t clocks = (uint64_t)period_us * f.slow_hz;
    if (clocks % 1000000U != 0U || clocks / 1000000U == 0U || clocks / 1000000U > UINT64_C(4294967296)) { return false; }
    const uint32_t reload = (uint32_t)(clocks / 1000000U - 1U);
    const ptmr_user_channel_config_t config = { .periodUnits = pTMR_PERIOD_UNITS_COUNTS,
        .period = reload, .chainChannel = false, .isInterruptEnabled = false };
    const uint32_t state = Interrupt_Lock();
    callbacks[c] = NULL;
    const bool ok = pTMR_DRV_InitChannel(0U, c, &config) == STATUS_SUCCESS &&
        pTMR_DRV_GetTimerPeriodByCount(0U, c) == reload;
    if (ok) { callbacks[c] = callback; }
    Interrupt_Unlock(state);
    return ok;
}
bool Timer_Start(uint8_t c)
{
    if (!initialized || c >= pTMR_CH_COUNT || callbacks[c] == NULL || running[c]) { return false; }
    const uint32_t state = Interrupt_Lock();
    pTMR_DRV_ClearInterruptFlagTimerChannels(0U, c);
    running[c] = true;
    pTMR_DRV_EnableTimerChannelInterrupt(0U, c);
    Interrupt_Enable(INTERRUPT_PTMR);
    pTMR_DRV_StartTimerChannels(0U, c);
    Interrupt_Unlock(state);
    return true;
}
bool Timer_Stop(uint8_t c)
{
    if (!initialized || c >= pTMR_CH_COUNT || !running[c]) { return false; }
    const uint32_t state = Interrupt_Lock();
    pTMR_DRV_StopTimerChannels(0U, c);
    pTMR_DRV_DisableTimerChannelInterrupt(0U, c);
    pTMR_DRV_ClearInterruptFlagTimerChannels(0U, c);
    running[c] = false;
    Interrupt_Unlock(state);
    return true;
}
void pTMR0_IRQHandler(void)
{
    for (uint8_t c = 0U; c < pTMR_CH_COUNT; ++c) {
        if (pTMR_DRV_GetInterruptFlagTimerChannels(0U, c) != 0U) {
            pTMR_DRV_ClearInterruptFlagTimerChannels(0U, c);
            if (running[c] && callbacks[c] != NULL) { callbacks[c](); }
        }
    }
}
