/**
 * @file evb_led.c
 * @brief 将用户 LED 逻辑状态转换为 EVB 的低有效 GPIO 输出。
 */

#include "evb_led.h"

#include "board_cfg.h"
#include "gpio.h"

bool EvbLed_Set(bool blue_on, bool green_on, bool red_on)
{
    /* 分别执行三次写入，某一路失败不跳过其余状态更新。 */
    const bool blue_ok = Gpio_Write(BOARD_LED_BLUE, !blue_on);
    const bool green_ok = Gpio_Write(BOARD_LED_GREEN, !green_on);
    const bool red_ok = Gpio_Write(BOARD_LED_RED, !red_on);

    return blue_ok && green_ok && red_ok;
}
