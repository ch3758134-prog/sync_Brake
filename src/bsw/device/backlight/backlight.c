/**
 * @file backlight.c
 * @brief RGB 背光独立通道开关；板级配置禁用时不操作 GPIO。
 */

#include "backlight.h"

#include <stddef.h>

#include "gpio.h"
#include "interrupt.h"

static Backlight_Config pins;
static bool ready;

static uint8_t CountChannels(uint8_t mask)
{
    return (uint8_t)(((mask & BACKLIGHT_RED) != 0U) + ((mask & BACKLIGHT_GREEN) != 0U) +
                     ((mask & BACKLIGHT_BLUE) != 0U));
}

static bool WriteMask(uint8_t mask)
{
    const bool red = Gpio_Write(pins.red, ((mask & BACKLIGHT_RED) != 0U) == pins.red_active_high);
    const bool green = Gpio_Write(pins.green, ((mask & BACKLIGHT_GREEN) != 0U) == pins.green_active_high);
    const bool blue = Gpio_Write(pins.blue, ((mask & BACKLIGHT_BLUE) != 0U) == pins.blue_active_high);

    return red && green && blue;
}

bool Backlight_Init(const Backlight_Config *config)
{
    if (ready || (config == NULL) || !config->enabled || !Interrupt_CanWait() ||
        (config->red == config->green) || (config->red == config->blue) || (config->green == config->blue) ||
        (config->max_active_channels < 1U) || (config->max_active_channels > 3U))
    {
        return false;
    }

    pins = *config;
    ready = WriteMask(0U);

    return ready;
}

bool Backlight_Set(uint8_t mask)
{
    if (!ready || !Interrupt_CanWait() || (mask > 7U) || (CountChannels(mask) > pins.max_active_channels))
    {
        return false;
    }

    /* 先关闭再开启，避免切换单色时短暂叠加负载。 */
    if (!WriteMask(0U) || ((mask != 0U) && !WriteMask(mask)))
    {
        /* 失败时尝试关闭；不宣称实际背光已关闭。 */
        (void)WriteMask(0U);
        ready = false;
        return false;
    }

    return true;
}
