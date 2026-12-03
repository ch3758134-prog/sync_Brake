/**
 * @file watchdog.c
 * @brief 基于云途 SDK 的 WDG0 普通模式配置和计数器刷新。
 */

#include "watchdog.h"

#include <stddef.h>

#include "bs_clock.h"
#include "interrupt.h"
#include "interrupt_manager.h"
#include "wdg_driver.h"
#include "wdg_hw_access.h"

#define WATCHDOG_INSTANCE (0U)

static bool attempted;
static bool ready;

bool Watchdog_Init(const Watchdog_Config *config)
{
    if ((config == NULL) || (config->timeout_ticks == 0U) ||
        attempted || !Interrupt_CanWait())
    {
        return false;
    }

    if (!Clock_EnablePeripheral(CLOCK_PERIPHERAL_WDG0))
    {
        return false;
    }

    attempted = true;

    /* 当前 EVB 启动代码关闭 WDG；不允许覆盖运行中的看门狗。 */
    if (WDG_IsEnabled(WDG0) || !WDG_IsUpdateEnabled(WDG0))
    {
        return false;
    }

    wdg_user_config_t sdk_config = {0};
    WDG_DRV_GetDefaultConfig(&sdk_config);
    sdk_config.clockSource = WDG_SIRC_CLOCK;
    sdk_config.timeoutValue = config->timeout_ticks;
    sdk_config.opMode.debug = config->run_in_debug;
    sdk_config.opMode.deepsleep = config->run_in_deepsleep;
    sdk_config.intEnable = false;
    sdk_config.winEnable = false;
    sdk_config.updateEnable = false;

    /* SDK WDG_Config 退出时无条件使能全局 IRQ，因此只允许在主循环调用。 */
    INT_SYS_DisableIRQ(WDG0_IRQn);
    INT_SYS_ClearPending(WDG0_IRQn);
    const status_t status = WDG_DRV_Init(WATCHDOG_INSTANCE, &sdk_config);
    INT_SYS_DisableIRQ(WDG0_IRQn);
    INT_SYS_ClearPending(WDG0_IRQn);

    if ((status != STATUS_SUCCESS) || !WDG_IsEnabled(WDG0))
    {
        return false;
    }

    wdg_user_config_t actual = {0};
    WDG_DRV_GetConfig(WATCHDOG_INSTANCE, &actual);

    ready = (actual.clockSource == WDG_SIRC_CLOCK) &&
            (actual.timeoutValue == config->timeout_ticks) &&
            (actual.opMode.debug == config->run_in_debug) &&
            (actual.opMode.deepsleep == config->run_in_deepsleep) &&
            !actual.winEnable && !actual.intEnable && !actual.updateEnable;

    return ready;
}

bool Watchdog_Feed(void)
{
    if (!ready || !Interrupt_CanWait() || !WDG_IsEnabled(WDG0))
    {
        return false;
    }

    WDG_DRV_Trigger(WATCHDOG_INSTANCE);

    return true;
}

bool Watchdog_ReadCounter(uint32_t *ticks)
{
    if (!ready || (ticks == NULL) || !WDG_IsEnabled(WDG0))
    {
        return false;
    }

    *ticks = WDG_DRV_GetCounter(WATCHDOG_INSTANCE);

    return true;
}
