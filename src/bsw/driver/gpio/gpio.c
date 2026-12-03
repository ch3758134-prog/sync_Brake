/**
 * @file gpio.c
 * @brief GPIO 配置表管理、逻辑通道访问和边沿事件处理。
 * @note 复用云途 PINS 驱动；本模块不定义板级实际引脚。
 */

#include "gpio.h"

#include <stddef.h>

#include "bs_clock.h"
#include "interrupt.h"
#include "pins_driver.h"

#define GPIO_PORT_PIN_COUNT (32U)

/* 与 Gpio_Port 枚举顺序对应；使用 SDK 提供的端口地址表。 */
static GPIO_Type *const ports[] = GPIO_BASE_PTRS;
static PCTRL_Type *const muxes[] = PCTRL_BASE_PTRS;

/* 配置表由 Board 持有，成功初始化后才向其他接口发布。 */
static const Gpio_Config *pins;
static uint8_t pin_count;

static bool IsValidChannel(uint8_t channel)
{
    return (pins != NULL) && (channel < pin_count);
}

static uint32_t GetPinMask(const Gpio_Config *pin_config)
{
    return UINT32_C(1) << pin_config->pin;
}

/** @brief 在接触硬件之前检查端口、引脚、方向和重复分配。 */
static bool ValidateConfig(const Gpio_Config *config, uint8_t count)
{
    if ((config == NULL) || (count == 0U))
    {
        return false;
    }

    for (uint8_t index = 0U; index < count; ++index)
    {
        const Gpio_Config *pin_config = &config[index];

        if (((unsigned)pin_config->port >= (sizeof(ports) / sizeof(ports[0]))) ||
            (pin_config->pin >= GPIO_PORT_PIN_COUNT) ||
            ((unsigned)pin_config->direction > GPIO_OUTPUT) ||
            ((unsigned)pin_config->pull > GPIO_PULL_DOWN))
        {
            return false;
        }

        for (uint8_t previous = 0U; previous < index; ++previous)
        {
            if ((pin_config->port == config[previous].port) &&
                (pin_config->pin == config[previous].pin))
            {
                return false;
            }
        }
    }

    return true;
}

/** @brief 初始化单个物理引脚，并回读方向、输入通路或输出初始值。 */
static bool InitPin(const Gpio_Config *pin_config)
{
    const pin_settings_config_t sdk_config =
    {
        .base = muxes[pin_config->port],
        .pinPortIdx = pin_config->pin,
        .pullConfig = (pin_config->pull == GPIO_PULL_UP) ? PCTRL_INTERNAL_PULL_UP_ENABLED :
                      (pin_config->pull == GPIO_PULL_DOWN) ? PCTRL_INTERNAL_PULL_DOWN_ENABLED :
                      PCTRL_INTERNAL_PULL_NOT_ENABLED,
        .rateSelect = PCTRL_SLOW_SLEW_RATE,
        .driveSelect = PCTRL_LOW_DRIVE_STRENGTH,
        .mux = PCTRL_MUX_AS_GPIO,
        .intConfig = PCTRL_DMA_INT_DISABLED,
        .clearIntFlag = true,
        .gpioBase = ports[pin_config->port],
        .direction = (pin_config->direction == GPIO_OUTPUT) ? GPIO_OUTPUT_DIRECTION : GPIO_INPUT_DIRECTION,
        .initValue = pin_config->initial_high ? 1U : 0U
    };

    /* 初始化期间尚无 GPIO IRQ 用户；E300001 禁用数字滤波。 */
    if (PINS_DRV_Init(1U, &sdk_config) != STATUS_SUCCESS)
    {
        return false;
    }

    GPIO_Type *const port = ports[pin_config->port];
    const uint32_t mask = GetPinMask(pin_config);

    /* 输入通路必须明确开启；全端口 RMW 只在初始化阶段执行。 */
    if (pin_config->direction == GPIO_INPUT)
    {
        PINS_DRV_SetPortInputDisable(port, PINS_DRV_GetPortInputDisable(port) & ~mask);

        if ((PINS_DRV_GetPortInputDisable(port) & mask) != 0U)
        {
            return false;
        }
    }

    const bool is_output = (PINS_DRV_GetPinsDirection(port) & mask) != 0U;

    if (is_output != (pin_config->direction == GPIO_OUTPUT))
    {
        return false;
    }

    if (is_output && (((PINS_DRV_GetPinsOutput(port) & mask) != 0U) != pin_config->initial_high))
    {
        return false;
    }

    return true;
}

bool Gpio_Init(const Gpio_Config *config, uint8_t count)
{
    if ((pins != NULL) || !ValidateConfig(config, count) ||
        !Clock_EnablePeripheral(CLOCK_PERIPHERAL_GPIO))
    {
        return false;
    }

    for (uint8_t index = 0U; index < count; ++index)
    {
        if (!InitPin(&config[index]))
        {
            /* 部分硬件可能已配置，但不会发布可用通道；由 Board 停止初始化。 */
            return false;
        }
    }

    pins = config;
    pin_count = count;

    return true;
}

bool Gpio_Read(uint8_t channel, bool *high)
{
    if (!IsValidChannel(channel) || (high == NULL) || (pins[channel].direction != GPIO_INPUT))
    {
        return false;
    }

    *high = PINS_DRV_ReadPin(ports[pins[channel].port], pins[channel].pin) != 0U;

    return true;
}

bool Gpio_Write(uint8_t channel, bool high)
{
    if (!IsValidChannel(channel) || (pins[channel].direction != GPIO_OUTPUT))
    {
        return false;
    }

    const Gpio_Config *pin_config = &pins[channel];

    /* E300002：写输出前读取中断标志；采用按位 PSOR/PCOR，不整端口写。 */
    (void)PINS_DRV_GetPortIntFlag(ports[pin_config->port]);

    if (high)
    {
        PINS_DRV_SetPins(ports[pin_config->port], GetPinMask(pin_config));
    }
    else
    {
        PINS_DRV_ClearPins(ports[pin_config->port], GetPinMask(pin_config));
    }

    return true;
}

bool Gpio_Toggle(uint8_t channel)
{
    if (!IsValidChannel(channel) || (pins[channel].direction != GPIO_OUTPUT))
    {
        return false;
    }

    /* 读输出锁存值并翻转时，避免中断上下文插入另一项写操作。 */
    const uint32_t interrupt_state = Interrupt_Lock();
    const bool high = (PINS_DRV_GetPinsOutput(ports[pins[channel].port]) &
                       GetPinMask(&pins[channel])) != 0U;
    const bool result = Gpio_Write(channel, !high);

    Interrupt_Unlock(interrupt_state);

    return result;
}

bool Gpio_ConfigureEdge(uint8_t channel, Gpio_Edge edge)
{
    static const gpio_interrupt_config_t modes[] =
    {
        PCTRL_DMA_INT_DISABLED,
        PCTRL_INT_RISING_EDGE,
        PCTRL_INT_FALLING_EDGE,
        PCTRL_INT_EITHER_EDGE
    };

    if (!IsValidChannel(channel) || (pins[channel].direction != GPIO_INPUT) ||
        ((unsigned)edge >= (sizeof(modes) / sizeof(modes[0]))))
    {
        return false;
    }

    const Gpio_Config *pin_config = &pins[channel];
    const uint32_t interrupt_state = Interrupt_Lock();

    /* 关闭旧触发模式并清除旧事件，再配置新的边沿。 */
    (void)PINS_DRV_GetPortIntFlag(ports[pin_config->port]);
    PINS_DRV_SetPinIntSel(ports[pin_config->port], pin_config->pin, PCTRL_DMA_INT_DISABLED);
    PINS_DRV_ClearPinIntFlagCmd(ports[pin_config->port], pin_config->pin);
    PINS_DRV_SetPinIntSel(ports[pin_config->port], pin_config->pin, modes[edge]);

    Interrupt_Unlock(interrupt_state);

    return true;
}

bool Gpio_TakeEdge(uint8_t channel)
{
    if (!IsValidChannel(channel) || (pins[channel].direction != GPIO_INPUT))
    {
        return false;
    }

    const Gpio_Config *pin_config = &pins[channel];

    if ((PINS_DRV_GetPortIntFlag(ports[pin_config->port]) & GetPinMask(pin_config)) == 0U)
    {
        return false;
    }

    PINS_DRV_ClearPinIntFlagCmd(ports[pin_config->port], pin_config->pin);

    return true;
}
