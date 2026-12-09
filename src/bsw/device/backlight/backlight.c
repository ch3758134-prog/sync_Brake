/**
 * @file backlight.c
 * @brief RGB 背光独立通道开关；未确认硬件时不操作 GPIO。
 */

#include "backlight.h"

#include <stddef.h>

#include "gpio.h"
#include "interrupt.h"

static Backlight_Config pins;
static bool ready;

static bool WriteMask(uint8_t mask)
{
    const bool red = Gpio_Write(pins.red, ((mask & BACKLIGHT_RED) != 0U) == pins.red_active_high);
    const bool green = Gpio_Write(pins.green, ((mask & BACKLIGHT_GREEN) != 0U) == pins.green_active_high);
    const bool blue = Gpio_Write(pins.blue, ((mask & BACKLIGHT_BLUE) != 0U) == pins.blue_active_high);

    return red && green && blue;
}

bool Backlight_Init(const Backlight_Config *config)
{
    if (ready || (config == NULL) || !config->hardware_confirmed || !Interrupt_CanWait() ||
        (config->red == config->green) || (config->red == config->blue) || (config->green == config->blue))
    {
        return false;
    }

    pins = *config;
    ready = WriteMask(0U);

    return ready;
}

bool Backlight_Set(uint8_t mask)
{
    if (!ready || !Interrupt_CanWait() || (mask > 7U))
    {
        return false;
    }

    if (!WriteMask(mask))
    {
        /* 失败时尝试关闭；不宣称实际背光已关闭。 */
        (void)WriteMask(0U);
        ready = false;
        return false;
    }

    return true;
}
