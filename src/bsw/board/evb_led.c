#include "evb_led.h"

#include <stdint.h>
#include "clock_manager.h"
#include "pins_driver.h"

#define LED_BLUE_PIN  (7U)
#define LED_GREEN_PIN (6U)
#define LED_RED_PIN   (5U)
#define LED_BLUE_MASK  (UINT32_C(1) << LED_BLUE_PIN)
#define LED_GREEN_MASK (UINT32_C(1) << LED_GREEN_PIN)
#define LED_RED_MASK   (UINT32_C(1) << LED_RED_PIN)
#define LED_MASK (LED_BLUE_MASK | LED_GREEN_MASK | LED_RED_MASK)

bool EvbLed_Init(void)
{
    const uint32_t pins[] = {LED_BLUE_PIN, LED_GREEN_PIN, LED_RED_PIN};
    uint32_t gpio_hz = 0U;
    uint32_t index;
    pin_settings_config_t config = {
        .base = PCTRLD,
        .pullConfig = PCTRL_INTERNAL_PULL_NOT_ENABLED,
        .rateSelect = PCTRL_SLOW_SLEW_RATE,
        .passiveFilter = false,
        .driveSelect = PCTRL_LOW_DRIVE_STRENGTH,
        .mux = PCTRL_MUX_AS_GPIO,
        .intConfig = PCTRL_DMA_INT_DISABLED,
        .clearIntFlag = true,
        .digitalFilter = false,
        .gpioBase = GPIOD,
        .direction = GPIO_OUTPUT_DIRECTION,
        .initValue = 1U
    };

    /* 只准备 GPIO 模块时钟，不切换系统时钟或其他外设。 */
    CLOCK_DRV_SetModuleClock(GPIO_CLK, false, CLK_SRC_FIRC, DIV_BY_1);
    CLOCK_DRV_SetModuleClock(GPIO_CLK, true, CLK_SRC_FIRC, DIV_BY_1);
    if ((CLOCK_SYS_GetFreq(GPIO_CLK, &gpio_hz) != STATUS_SUCCESS) ||
        (gpio_hz == 0U))
    {
        return false;
    }

    /* 低电平点亮；SDK 在开启输出方向前设置初始高电平。 */
    for (index = 0U; index < (sizeof(pins) / sizeof(pins[0])); ++index)
    {
        config.pinPortIdx = pins[index];
        if (PINS_DRV_Init(1U, &config) != STATUS_SUCCESS)
        {
            return false;
        }
    }

    /* 回读方向和输出锁存值，不将其视为实际灯光反馈。 */
    return ((PINS_DRV_GetPinsDirection(GPIOD) & LED_MASK) == LED_MASK) &&
           ((PINS_DRV_GetPinsOutput(GPIOD) & LED_MASK) == LED_MASK);
}

void EvbLed_Set(bool blue_on, bool green_on, bool red_on)
{
    uint32_t on_mask = 0U;

    if (blue_on)
    {
        on_mask |= LED_BLUE_MASK;
    }
    if (green_on)
    {
        on_mask |= LED_GREEN_MASK;
    }
    if (red_on)
    {
        on_mask |= LED_RED_MASK;
    }

    /* 按位操作输出，仅影响三个 LED；本测试不使用 GPIO 中断。 */
    PINS_DRV_SetPins(GPIOD, LED_MASK & ~on_mask);
    PINS_DRV_ClearPins(GPIOD, on_mask);
}
