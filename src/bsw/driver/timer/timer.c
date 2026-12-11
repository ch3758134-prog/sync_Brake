/**
 * @file timer.c
 * @brief 基于官方 pTMR 驱动的周期定时与共享中断分派。
 */

#include "timer.h"

#include <stddef.h>

#include "bs_clock.h"
#include "interrupt.h"
#include "ptmr_driver.h"

#define TIMER_INSTANCE          (0U)
#define TIMER_US_PER_SECOND     (1000000U)
#define TIMER_MAX_CLOCK_COUNTS  UINT64_C(4294967296)

/* 由主循环在临界区内更新，ISR 读取；配置仅允许在通道停止时进行。 */
static Timer_Callback volatile callbacks[pTMR_CH_COUNT];
static volatile bool running[pTMR_CH_COUNT];
static bool initialized;

/* 向量表引用的共享中断入口。 */
void pTMR0_IRQHandler(void);

bool Timer_Init(uint8_t priority)
{
    ptmr_user_config_t config;

    if (initialized || !Clock_EnablePeripheral(CLOCK_PERIPHERAL_PTMR) ||
        !Interrupt_Configure(INTERRUPT_PTMR, priority))
    {
        return false;
    }

    pTMR_DRV_GetDefaultConfig(&config);
    pTMR_DRV_Init(TIMER_INSTANCE, &config);

    /* SDK Reset 循环按 IRQ 数而非通道数；因此显式清理四个通道。 */
    for (uint8_t channel = 0U; channel < pTMR_CH_COUNT; ++channel)
    {
        pTMR_DRV_StopTimerChannels(TIMER_INSTANCE, channel);
        pTMR_DRV_DisableTimerChannelInterrupt(TIMER_INSTANCE, channel);
        pTMR_DRV_ClearInterruptFlagTimerChannels(TIMER_INSTANCE, channel);
    }

    initialized = true;

    return true;
}

bool Timer_Configure(uint8_t channel, uint32_t period_us, Timer_Callback callback)
{
    Clock_Frequencies frequencies;

    if (!initialized || (channel >= pTMR_CH_COUNT) || running[channel] ||
        (callback == NULL) || (period_us == 0U) || !Clock_Read(&frequencies))
    {
        return false;
    }

    /* LE0 的 pTMR 时钟来自慢速总线。使用 64 位中间值防止乘法溢出。 */
    const uint64_t clocks = (uint64_t)period_us * frequencies.slow_hz;
    const uint64_t counts = clocks / TIMER_US_PER_SECOND;

    /* 不允许悄悄截断不能整除的周期，重载值必须落入 32 位范围。 */
    if (((clocks % TIMER_US_PER_SECOND) != 0U) || (counts == 0U) ||
        (counts > TIMER_MAX_CLOCK_COUNTS))
    {
        return false;
    }

    const uint32_t reload = (uint32_t)(counts - 1U);
    const ptmr_user_channel_config_t config =
    {
        .periodUnits = pTMR_PERIOD_UNITS_COUNTS,
        .period = reload,
        .chainChannel = false,
        .isInterruptEnabled = false
    };

    const uint32_t interrupt_state = Interrupt_Lock();

    /* 配置失败时不保留旧回调，防止误启动无效通道。 */
    callbacks[channel] = NULL;
    const bool configured = (pTMR_DRV_InitChannel(TIMER_INSTANCE, channel, &config) == STATUS_SUCCESS) &&
                            (pTMR_DRV_GetTimerPeriodByCount(TIMER_INSTANCE, channel) == reload);

    if (configured)
    {
        callbacks[channel] = callback;
    }

    Interrupt_Unlock(interrupt_state);

    return configured;
}

bool Timer_Start(uint8_t channel)
{
    if (!initialized || (channel >= pTMR_CH_COUNT) ||
        (callbacks[channel] == NULL) || running[channel])
    {
        return false;
    }

    const uint32_t interrupt_state = Interrupt_Lock();

    pTMR_DRV_ClearInterruptFlagTimerChannels(TIMER_INSTANCE, channel);
    running[channel] = true;
    pTMR_DRV_EnableTimerChannelInterrupt(TIMER_INSTANCE, channel);
    Interrupt_Enable(INTERRUPT_PTMR);
    pTMR_DRV_StartTimerChannels(TIMER_INSTANCE, channel);

    Interrupt_Unlock(interrupt_state);

    return true;
}

bool Timer_StartCounter(uint8_t channel)
{
    if (!initialized || (channel >= pTMR_CH_COUNT) || running[channel] || (callbacks[channel] != NULL))
    {
        return false;
    }

    const ptmr_user_channel_config_t config =
    {
        .periodUnits = pTMR_PERIOD_UNITS_COUNTS,
        .period = UINT32_MAX,
        .chainChannel = false,
        .isInterruptEnabled = false
    };
    const uint32_t interrupt_state = Interrupt_Lock();
    const bool configured = (pTMR_DRV_InitChannel(TIMER_INSTANCE, channel, &config) == STATUS_SUCCESS) &&
                            (pTMR_DRV_GetTimerPeriodByCount(TIMER_INSTANCE, channel) == UINT32_MAX);

    if (configured)
    {
        pTMR_DRV_DisableTimerChannelInterrupt(TIMER_INSTANCE, channel);
        pTMR_DRV_ClearInterruptFlagTimerChannels(TIMER_INSTANCE, channel);
        running[channel] = true;
        pTMR_DRV_StartTimerChannels(TIMER_INSTANCE, channel);
    }

    Interrupt_Unlock(interrupt_state);
    return configured;
}

bool Timer_ReadCounter(uint8_t channel, uint32_t *count)
{
    if (!initialized || (channel >= pTMR_CH_COUNT) || !running[channel] ||
        (callbacks[channel] != NULL) || (count == NULL))
    {
        return false;
    }

    *count = pTMR_DRV_GetCurrentTimerCount(TIMER_INSTANCE, channel);
    return true;
}

bool Timer_Stop(uint8_t channel)
{
    if (!initialized || (channel >= pTMR_CH_COUNT) || !running[channel])
    {
        return false;
    }

    const uint32_t interrupt_state = Interrupt_Lock();

    pTMR_DRV_StopTimerChannels(TIMER_INSTANCE, channel);
    pTMR_DRV_DisableTimerChannelInterrupt(TIMER_INSTANCE, channel);
    pTMR_DRV_ClearInterruptFlagTimerChannels(TIMER_INSTANCE, channel);
    running[channel] = false;

    /* IRQ 为多个通道共享，停止单通道不能关闭整个 NVIC IRQ。 */
    Interrupt_Unlock(interrupt_state);

    return true;
}

/** @brief 清除各通道的事件并分派已注册回调；ISR 内不执行阻塞操作。 */
void pTMR0_IRQHandler(void)
{
    for (uint8_t channel = 0U; channel < pTMR_CH_COUNT; ++channel)
    {
        if (pTMR_DRV_GetInterruptFlagTimerChannels(TIMER_INSTANCE, channel) != 0U)
        {
            pTMR_DRV_ClearInterruptFlagTimerChannels(TIMER_INSTANCE, channel);

            if (running[channel] && (callbacks[channel] != NULL))
            {
                callbacks[channel]();
            }
        }
    }
}
