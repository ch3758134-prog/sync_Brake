#include "bs_clock.h"
#include <stddef.h>
#include "clock_manager.h"
#include "scu_hw_access.h"
static bool initialized;
bool Clock_Read(Clock_Frequencies *out)
{
    if (out == NULL) { return false; }
    *out = (Clock_Frequencies){0};
    return (CLOCK_SYS_GetFreq(CORE_CLK, &out->core_hz) == STATUS_SUCCESS) &&
           (CLOCK_SYS_GetFreq(FAST_BUS_CLK, &out->fast_hz) == STATUS_SUCCESS) &&
           (CLOCK_SYS_GetFreq(SLOW_BUS_CLK, &out->slow_hz) == STATUS_SUCCESS) &&
           out->core_hz && out->fast_hz && out->slow_hz;
}
bool Clock_Init(const Clock_Config *config)
{
    Clock_Frequencies freq;
    if (initialized || config == NULL || config->core_div == 0U || config->core_div > 16U ||
        config->fast_div == 0U || config->fast_div > 16U || config->slow_div == 0U ||
        config->slow_div > 16U || config->flash_wait > 3U) { return false; }
    const uint32_t core = FEATURE_SCU_FIRC_FREQ / config->core_div;
    const uint32_t fast = core / config->fast_div;
    const uint32_t slow = fast / config->slow_div;
    /* RM 12.3.2 与 EFM RWS：只允许有明确余量的固定运行配置。 */
    if (core > 48000000U || fast > 48000000U || slow > 24000000U ||
        core > 24000000U * (1U + config->flash_wait)) { return false; }
    const scu_config_t scu = {
        .fircEnable = true, .sysClkSrc = SCU_SYSTEM_CLOCK_SRC_FIRC,
        .sysDiv = config->core_div - 1U, .fastBusDiv = config->fast_div - 1U,
        .slowBusDiv = config->slow_div - 1U, .flashDiv = config->flash_wait
    };
    /* 本阶段不启用 CMU 复位，传入配置使 SDK 执行 FIRC 就绪等待。 */
    const cmu_config_t cmu = {0};
    const clock_user_config_t sdk = { .scuConfigPtr = &scu, .cmuConfigPtr = &cmu };
    initialized = (CLOCK_SYS_SetConfiguration(&sdk) == STATUS_SUCCESS) &&
        SCU_GetFIRCValid(SCU) && Clock_Read(&freq) && freq.core_hz == core && freq.fast_hz == fast && freq.slow_hz == slow;
    return initialized;
}
bool Clock_EnablePeripheral(Clock_Peripheral peripheral)
{
    static bool enabled[2];
    uint32_t hz = 0U;
    if (!initialized || (unsigned)peripheral >= 2U) { return false; }
    const clock_names_t name = (peripheral == CLOCK_PERIPHERAL_GPIO) ? GPIO_CLK : pTMR0_CLK;
    if (!enabled[peripheral]) {
        /* E130001：启动阶段一次配置，运行期不切换分频。 */
        CLOCK_DRV_SetModuleClock(name, false, CLK_SRC_FIRC, DIV_BY_1);
        CLOCK_DRV_SetModuleClock(name, true, CLK_SRC_FIRC, DIV_BY_1);
        enabled[peripheral] = CLOCK_SYS_GetFreq(name, &hz) == STATUS_SUCCESS && hz != 0U;
    }
    return enabled[peripheral];
}
