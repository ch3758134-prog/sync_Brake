#include "evb_led.h"
#include "board_cfg.h"
#include "gpio.h"
void EvbLed_Set(bool blue_on, bool green_on, bool red_on)
{
    (void)Gpio_Write(BOARD_LED_BLUE, !blue_on);
    (void)Gpio_Write(BOARD_LED_GREEN, !green_on);
    (void)Gpio_Write(BOARD_LED_RED, !red_on);
}
