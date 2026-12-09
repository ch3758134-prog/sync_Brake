/**
 * @file bs_clock.c
 * @brief 基于云途 SDK 的固定 FIRC 时钟树及外设时钟管理。
 */

#include "bs_clock.h"

#include <stddef.h>

#include "clock_manager.h"
#include "ipc_hw_access.h"
#include "scu_hw_access.h"

/* LE0 时钟及 Flash 访问限制，依据 RM 1.8 §12.3.2 与 EFM RWS。 */
#define CLOCK_MAX_DIVIDER         (16U)
#define CLOCK_MAX_FLASH_WAIT      (3U)
#define CLOCK_MAX_CORE_HZ         (48000000U)
#define CLOCK_MAX_FAST_BUS_HZ     (48000000U)
#define CLOCK_MAX_SLOW_BUS_HZ     (24000000U)
#define CLOCK_FLASH_BASE_HZ       (24000000U)

static bool initialized;

bool Clock_Read(Clock_Frequencies *out)
{
    if (out == NULL)
    {
        return false;
    }

    *out = (Clock_Frequencies){0};

    /* SDK 根据实际寄存器配置推算频率，不是外部仪器测量值。 */
    return (CLOCK_SYS_GetFreq(CORE_CLK, &out->core_hz) == STATUS_SUCCESS) &&
           (CLOCK_SYS_GetFreq(FAST_BUS_CLK, &out->fast_hz) == STATUS_SUCCESS) &&
           (CLOCK_SYS_GetFreq(SLOW_BUS_CLK, &out->slow_hz) == STATUS_SUCCESS) &&
           (out->core_hz != 0U) && (out->fast_hz != 0U) && (out->slow_hz != 0U);
}

bool Clock_Init(const Clock_Config *config)
{
    Clock_Frequencies frequencies;

    /* 必须在计算分频之前检查参数，避免除零及非法寄存器编码。 */
    if (initialized || (config == NULL) ||
        (config->core_div == 0U) || (config->core_div > CLOCK_MAX_DIVIDER) ||
        (config->fast_div == 0U) || (config->fast_div > CLOCK_MAX_DIVIDER) ||
        (config->slow_div == 0U) || (config->slow_div > CLOCK_MAX_DIVIDER) ||
        (config->flash_wait > CLOCK_MAX_FLASH_WAIT))
    {
        return false;
    }

    const uint32_t core_hz = FEATURE_SCU_FIRC_FREQ / config->core_div;
    const uint32_t fast_hz = core_hz / config->fast_div;
    const uint32_t slow_hz = fast_hz / config->slow_div;

    /* 当前固定运行方案必须符合总线频率上限及 Flash 访问条件。 */
    if ((core_hz > CLOCK_MAX_CORE_HZ) || (fast_hz > CLOCK_MAX_FAST_BUS_HZ) ||
        (slow_hz > CLOCK_MAX_SLOW_BUS_HZ) ||
        (core_hz > CLOCK_FLASH_BASE_HZ * (1U + config->flash_wait)))
    {
        return false;
    }

    const scu_config_t scu_config =
    {
        .fircEnable = true,
        .sysClkSrc = SCU_SYSTEM_CLOCK_SRC_FIRC,
        .sysDiv = config->core_div - 1U,
        .fastBusDiv = config->fast_div - 1U,
        .slowBusDiv = config->slow_div - 1U,
        .flashDiv = config->flash_wait
    };

    /* 本阶段不启用 CMU 复位；提供配置使 SDK 执行 FIRC 就绪等待。 */
    const cmu_config_t cmu_config = {0};
    const clock_user_config_t sdk_config =
    {
        .scuConfigPtr = &scu_config,
        .cmuConfigPtr = &cmu_config
    };

    /* 只有配置成功、振荡器就绪及三项频率一致，才允许外设初始化。 */
    initialized = (CLOCK_SYS_SetConfiguration(&sdk_config) == STATUS_SUCCESS) &&
                  SCU_GetFIRCValid(SCU) && Clock_Read(&frequencies) &&
                  (frequencies.core_hz == core_hz) &&
                  (frequencies.fast_hz == fast_hz) &&
                  (frequencies.slow_hz == slow_hz);

    return initialized;
}

bool Clock_EnablePeripheral(Clock_Peripheral peripheral)
{
    static bool enabled[CLOCK_PERIPHERAL_COUNT];
    uint32_t frequency_hz = 0U;

    if (!initialized || ((unsigned)peripheral >= CLOCK_PERIPHERAL_COUNT))
    {
        return false;
    }

    if (!enabled[peripheral])
    {
        if (peripheral == CLOCK_PERIPHERAL_PTMR)
        {
            /* LE0 的 pTMR 使用慢速总线计数；IPC 只需使能门控。 */
            IPC_SetClockMode(&IPC->CTRL[IPC_pTMR0_INDEX], true);

            enabled[peripheral] = IPC_GetClockMode(IPC, pTMR0_CLK) &&
                                  (CLOCK_SYS_GetFreq(SLOW_BUS_CLK, &frequency_hz) == STATUS_SUCCESS) &&
                                  (frequency_hz != 0U);
        }
        else if ((peripheral == CLOCK_PERIPHERAL_ADC0) || (peripheral == CLOCK_PERIPHERAL_CAN0))
        {
            /* ADC 12 MHz 功能时钟；CAN 48 MHz 功能时钟，PE 选择待波形验收。 */
            const bool adc = peripheral == CLOCK_PERIPHERAL_ADC0;
            const clock_names_t name = adc ? ADC0_CLK : FlexCAN0_CLK;

            CLOCK_DRV_SetModuleClock(name, false, CLK_SRC_FIRC, adc ? DIV_BY_4 : DIV_BY_1);
            CLOCK_DRV_SetModuleClock(name, true, CLK_SRC_FIRC, adc ? DIV_BY_4 : DIV_BY_1);

            enabled[peripheral] = (CLOCK_SYS_GetFreq(name, &frequency_hz) == STATUS_SUCCESS) &&
                                  (frequency_hz == (FEATURE_SCU_FIRC_FREQ / (adc ? 4U : 1U)));
        }
        else if ((peripheral >= CLOCK_PERIPHERAL_ETMR0) && (peripheral <= CLOCK_PERIPHERAL_ETMR2))
        {
            static const clock_names_t names[] = eTMR_IPC_CLK;
            static const uint8_t indices[] = {IPC_eTMR0_INDEX, IPC_eTMR1_INDEX, IPC_eTMR2_INDEX};
            const uint8_t index = (uint8_t)(peripheral - CLOCK_PERIPHERAL_ETMR0);

            IPC_SetClockMode(&IPC->CTRL[indices[index]], true);
            enabled[peripheral] = IPC_GetClockMode(IPC, names[index]);
        }
        else if (peripheral == CLOCK_PERIPHERAL_EFM)
        {
            IPC_SetClockMode(&IPC->CTRL[IPC_EFM_INDEX], true);
            enabled[peripheral] = IPC_GetClockMode(IPC, EFM_CLK);
        }
        else if (peripheral == CLOCK_PERIPHERAL_WDG0)
        {
            /* WDG 的计数源由 WDG_CR.CLKSRC 选择；IPC 仅管理访问门控。 */
            IPC_SetClockMode(&IPC->CTRL[IPC_WDG0_INDEX], true);
            enabled[peripheral] = IPC_GetClockMode(IPC, WDG0_CLK);
        }
        else if (peripheral == CLOCK_PERIPHERAL_SPI2)
        {
            /* LCD SPI2 功能时钟 FIRC/4 = 12 MHz；不改变系统时钟树。 */
            CLOCK_DRV_SetModuleClock(SPI2_CLK, false, CLK_SRC_FIRC, DIV_BY_4);
            CLOCK_DRV_SetModuleClock(SPI2_CLK, true, CLK_SRC_FIRC, DIV_BY_4);

            enabled[peripheral] = (CLOCK_SYS_GetFreq(SPI2_CLK, &frequency_hz) == STATUS_SUCCESS) &&
                                  (frequency_hz == (FEATURE_SCU_FIRC_FREQ / 4U));
        }
        else if (peripheral >= CLOCK_PERIPHERAL_I2C0)
        {
            /* SDK MasterInit 的空闲检查使用 core/input 整数比。
             * 选择 FIRC/4 = 12 MHz，避免当前 24 MHz core 下比值为 0。
             */
            static const clock_names_t i2c_clocks[] = I2C_CLOCK_NAMES;
            const clock_names_t name = i2c_clocks[peripheral - CLOCK_PERIPHERAL_I2C0];

            CLOCK_DRV_SetModuleClock(name, false, CLK_SRC_FIRC, DIV_BY_4);
            CLOCK_DRV_SetModuleClock(name, true, CLK_SRC_FIRC, DIV_BY_4);

            enabled[peripheral] = (CLOCK_SYS_GetFreq(name, &frequency_hz) == STATUS_SUCCESS) &&
                                  (frequency_hz == (FEATURE_SCU_FIRC_FREQ / 4U));
        }
        else if (peripheral >= CLOCK_PERIPHERAL_UART0)
        {
            /* UART 使用独立 IPC 功能时钟，保持已实测发送成功的 FIRC 方案。 */
            static const clock_names_t uart_clocks[] = UART_CLOCK_NAMES;
            const clock_names_t name = uart_clocks[peripheral - CLOCK_PERIPHERAL_UART0];

            CLOCK_DRV_SetModuleClock(name, false, CLK_SRC_FIRC, DIV_BY_1);
            CLOCK_DRV_SetModuleClock(name, true, CLK_SRC_FIRC, DIV_BY_1);

            enabled[peripheral] = (CLOCK_SYS_GetFreq(name, &frequency_hz) == STATUS_SUCCESS) &&
                                  (frequency_hz == FEATURE_SCU_FIRC_FREQ);
        }
        else
        {
            /* 保持已通过实板点灯的 GPIO 时钟配置。 */
            CLOCK_DRV_SetModuleClock(GPIO_CLK, false, CLK_SRC_FIRC, DIV_BY_1);
            CLOCK_DRV_SetModuleClock(GPIO_CLK, true, CLK_SRC_FIRC, DIV_BY_1);

            enabled[peripheral] = (CLOCK_SYS_GetFreq(GPIO_CLK, &frequency_hz) == STATUS_SUCCESS) &&
                                  (frequency_hz != 0U);
        }
    }

    return enabled[peripheral];
}
