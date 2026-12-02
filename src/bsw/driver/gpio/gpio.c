#include "gpio.h"
#include "bs_clock.h"
#include "interrupt.h"
#include "pins_driver.h"
#include <stddef.h>
static GPIO_Type *const ports[] = GPIO_BASE_PTRS;
static PCTRL_Type *const muxes[] = PCTRL_BASE_PTRS;
static const Gpio_Config *pins;
static uint8_t pin_count;
static bool Valid(uint8_t c) { return pins != NULL && c < pin_count; }
static uint32_t Mask(const Gpio_Config *p) { return UINT32_C(1) << p->pin; }
bool Gpio_Init(const Gpio_Config *config, uint8_t count)
{
    if (pins != NULL || config == NULL || count == 0U) { return false; }
    for (uint8_t i = 0U; i < count; ++i) {
        const Gpio_Config *p = &config[i];
        if ((unsigned)p->port >= sizeof(ports)/sizeof(ports[0]) || p->pin >= 32U ||
            (unsigned)p->direction > GPIO_OUTPUT || (unsigned)p->pull > GPIO_PULL_DOWN) { return false; }
        for (uint8_t j = 0U; j < i; ++j) {
            if (p->port == config[j].port && p->pin == config[j].pin) { return false; }
        }
    }
    if (!Clock_EnablePeripheral(CLOCK_PERIPHERAL_GPIO)) { return false; }
    for (uint8_t i = 0U; i < count; ++i) {
        const Gpio_Config *p = &config[i];
        const pin_settings_config_t sdk = {
            .base = muxes[p->port], .pinPortIdx = p->pin,
            .pullConfig = p->pull == GPIO_PULL_UP ? PCTRL_INTERNAL_PULL_UP_ENABLED :
                         p->pull == GPIO_PULL_DOWN ? PCTRL_INTERNAL_PULL_DOWN_ENABLED : PCTRL_INTERNAL_PULL_NOT_ENABLED,
            .rateSelect = PCTRL_SLOW_SLEW_RATE, .driveSelect = PCTRL_LOW_DRIVE_STRENGTH,
            .mux = PCTRL_MUX_AS_GPIO, .intConfig = PCTRL_DMA_INT_DISABLED,
            .clearIntFlag = true, .gpioBase = ports[p->port],
            .direction = p->direction == GPIO_OUTPUT ? GPIO_OUTPUT_DIRECTION : GPIO_INPUT_DIRECTION,
            .initValue = p->initial_high ? 1U : 0U
        };
        /* 初始化期间尚无 GPIO IRQ 用户；E300001 禁用数字滤波。 */
        if (PINS_DRV_Init(1U, &sdk) != STATUS_SUCCESS) { return false; }
        /* 输入通路必须明确开启；全端口 RMW 仅在初始化、无 IRQ 时执行。 */
        if (p->direction == GPIO_INPUT) {
            PINS_DRV_SetPortInputDisable(ports[p->port], PINS_DRV_GetPortInputDisable(ports[p->port]) & ~Mask(p));
            if ((PINS_DRV_GetPortInputDisable(ports[p->port]) & Mask(p)) != 0U) { return false; }
        }
        const bool output = (PINS_DRV_GetPinsDirection(ports[p->port]) & Mask(p)) != 0U;
        if (output != (p->direction == GPIO_OUTPUT)) { return false; }
        if (output && (((PINS_DRV_GetPinsOutput(ports[p->port]) & Mask(p)) != 0U) != p->initial_high)) { return false; }
    }
    pins = config; pin_count = count;
    return true;
}
bool Gpio_Read(uint8_t c, bool *high)
{
    if (!Valid(c) || high == NULL) { return false; }
    *high = PINS_DRV_ReadPin(ports[pins[c].port], pins[c].pin) != 0U;
    return true;
}
bool Gpio_Write(uint8_t c, bool high)
{
    if (!Valid(c) || pins[c].direction != GPIO_OUTPUT) { return false; }
    const Gpio_Config *p = &pins[c];
    /* E300002：读取标志，按位 PSOR/PCOR，不整端口写。 */
    (void)PINS_DRV_GetPortIntFlag(ports[p->port]);
    if (high) { PINS_DRV_SetPins(ports[p->port], Mask(p)); }
    else { PINS_DRV_ClearPins(ports[p->port], Mask(p)); }
    return true;
}
bool Gpio_Toggle(uint8_t c)
{
    if (!Valid(c) || pins[c].direction != GPIO_OUTPUT) { return false; }
    const uint32_t state = Interrupt_Lock();
    const bool high = (PINS_DRV_GetPinsOutput(ports[pins[c].port]) & Mask(&pins[c])) != 0U;
    const bool result = Gpio_Write(c, !high);
    Interrupt_Unlock(state);
    return result;
}
bool Gpio_ConfigureEdge(uint8_t c, Gpio_Edge edge)
{
    static const gpio_interrupt_config_t modes[] = { PCTRL_DMA_INT_DISABLED, PCTRL_INT_RISING_EDGE,
        PCTRL_INT_FALLING_EDGE, PCTRL_INT_EITHER_EDGE };
    if (!Valid(c) || pins[c].direction != GPIO_INPUT || (unsigned)edge >= sizeof(modes)/sizeof(modes[0])) { return false; }
    const Gpio_Config *p = &pins[c];
    const uint32_t state = Interrupt_Lock();
    (void)PINS_DRV_GetPortIntFlag(ports[p->port]);
    PINS_DRV_SetPinIntSel(ports[p->port], p->pin, PCTRL_DMA_INT_DISABLED);
    PINS_DRV_ClearPinIntFlagCmd(ports[p->port], p->pin);
    PINS_DRV_SetPinIntSel(ports[p->port], p->pin, modes[edge]);
    Interrupt_Unlock(state);
    return true;
}
bool Gpio_TakeEdge(uint8_t c)
{
    if (!Valid(c) || pins[c].direction != GPIO_INPUT) { return false; }
    const Gpio_Config *p = &pins[c];
    if ((PINS_DRV_GetPortIntFlag(ports[p->port]) & Mask(p)) == 0U) { return false; }
    PINS_DRV_ClearPinIntFlagCmd(ports[p->port], p->pin);
    return true;
}
