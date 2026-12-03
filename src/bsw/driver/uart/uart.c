/**
 * @file uart.c
 * @brief 基于云途 SDK 的 UART 初始化及非阻塞字节收发。
 * @note 当前使用轮询访问，不启用 UART IRQ 或 DMA 传输。
 */

#include "uart.h"

#include <stddef.h>

#include "bs_clock.h"
#include "interrupt.h"
#include "interrupt_manager.h"
#include "pins_driver.h"
#include "uart_driver.h"
#include "uart_hw_access.h"

#define UART_MIN_BAUD_RATE (9600U)
#define UART_MAX_BAUD_RATE (1000000U)

static UART_Type *const uart_bases[] = UART_BASE_PTRS;
static const IRQn_Type uart_irqs[] = UART_RX_TX_IRQS;
static GPIO_Type *const gpio_bases[] = GPIO_BASE_PTRS;
static PCTRL_Type *const pin_bases[] = PCTRL_BASE_PTRS;

/* SDK 持有状态地址；各实例独立，初始化失败后不重新进入 SDK 初始化。 */
static uart_state_t uart_states[UART_INSTANCE_COUNT];
static bool attempted[UART_INSTANCE_COUNT];
static bool ready[UART_INSTANCE_COUNT];

static bool ValidPin(const Uart_Pin *pin)
{
    return ((unsigned)pin->port < (sizeof(gpio_bases) / sizeof(gpio_bases[0]))) &&
           (pin->pin < 32U) && (pin->mux >= 2U) && (pin->mux <= 7U);
}

static bool InitPin(const Uart_Pin *pin, bool receive)
{
    GPIO_Type *const gpio = gpio_bases[pin->port];
    PCTRL_Type *const port = pin_bases[pin->port];

    const pin_settings_config_t config =
    {
        .base = port,
        .pinPortIdx = pin->pin,
        .pullConfig = PCTRL_INTERNAL_PULL_UP_ENABLED,
        .rateSelect = PCTRL_SLOW_SLEW_RATE,
        .driveSelect = PCTRL_LOW_DRIVE_STRENGTH,
        .mux = (port_mux_t)pin->mux,
        .intConfig = PCTRL_DMA_INT_DISABLED,
        .clearIntFlag = true,
        .gpioBase = gpio,
        .direction = GPIO_UNSPECIFIED_DIRECTION
    };

    if ((PINS_DRV_Init(1U, &config) != STATUS_SUCCESS) ||
        ((port->PCR[pin->pin] & PCTRL_PCR_MUX_MASK) != PCTRL_PCR_MUX(pin->mux)))
    {
        return false;
    }

    if (receive)
    {
        const uint32_t mask = UINT32_C(1) << pin->pin;
        PINS_DRV_SetPortInputDisable(gpio, PINS_DRV_GetPortInputDisable(gpio) & ~mask);

        return (PINS_DRV_GetPortInputDisable(gpio) & mask) == 0U;
    }

    return true;
}

bool Uart_Init(const Uart_Config *config)
{
    if ((config == NULL) || (config->instance >= UART_INSTANCE_COUNT) ||
        !ValidPin(&config->tx) || !ValidPin(&config->rx) ||
        ((config->tx.port == config->rx.port) && (config->tx.pin == config->rx.pin)) ||
        (config->baud_rate < UART_MIN_BAUD_RATE) || (config->baud_rate > UART_MAX_BAUD_RATE) ||
        ((config->data_bits != 7U) && (config->data_bits != 8U)) ||
        ((config->stop_bits != 1U) && (config->stop_bits != 2U)) ||
        ((unsigned)config->parity > UART_PARITY_ODD_BIT))
    {
        return false;
    }

    const uint8_t instance = config->instance;

    if (attempted[instance] || !Interrupt_CanWait())
    {
        return false;
    }

    attempted[instance] = true;

    const Clock_Peripheral clock = (Clock_Peripheral)(CLOCK_PERIPHERAL_UART0 + instance);

    if (!Clock_EnablePeripheral(CLOCK_PERIPHERAL_GPIO) || !Clock_EnablePeripheral(clock) ||
        !InitPin(&config->tx, false) || !InitPin(&config->rx, true))
    {
        return false;
    }

    uart_user_config_t sdk_config = {0};
    UART_DRV_GetDefaultConfig(&sdk_config);
    sdk_config.baudRate = config->baud_rate;
    sdk_config.bitCountPerChar = (config->data_bits == 7U) ? UART_7_BITS_PER_CHAR : UART_8_BITS_PER_CHAR;
    sdk_config.stopBitCount = (config->stop_bits == 2U) ? UART_TWO_STOP_BIT : UART_ONE_STOP_BIT;
    sdk_config.parityMode = (config->parity == UART_PARITY_EVEN_BIT) ? UART_PARITY_EVEN :
                            (config->parity == UART_PARITY_ODD_BIT) ? UART_PARITY_ODD : UART_PARITY_DISABLED;

    /* SDK 初始化会安装并使能 IRQ；轮询模式下保持该 IRQ 禁用。 */
    const uint32_t interrupt_state = Interrupt_Lock();
    const status_t status = UART_DRV_Init(instance, &uart_states[instance], &sdk_config);
    INT_SYS_DisableIRQ(uart_irqs[instance]);
    INT_SYS_ClearPending(uart_irqs[instance]);
    Interrupt_Unlock(interrupt_state);

    UART_Type *const base = uart_bases[instance];

    if ((status != STATUS_SUCCESS) || (UART_GetBaudRateDivisor(base) == 0U))
    {
        return false;
    }

    uint32_t actual_baud = 0U;
    UART_DRV_GetBaudRate(instance, &actual_baud);
    const uint32_t error = (actual_baud > config->baud_rate) ?
                           (actual_baud - config->baud_rate) : (config->baud_rate - actual_baud);

    /* 配置值误差不超过 2%；不代表振荡器的实际频率已测量。 */
    if (error > (config->baud_rate / 50U))
    {
        return false;
    }

    /* RX FIFO 只初始化一次，避免每读一个字节就关闭接收并清空 FIFO。 */
    UART_ResetRxFifo(base);
    UART_SetRxFifoWatermark(base, 0U);
    UART_EnableRxFifo(base, true);
    UART_SetReceiverCmd(base, true);
    UART_SetTransmitterCmd(base, true);

    ready[instance] = true;

    return true;
}

Uart_Result Uart_TryWriteByte(uint8_t instance, uint8_t data)
{
    if ((instance >= UART_INSTANCE_COUNT) || !ready[instance])
    {
        return UART_RESULT_INVALID;
    }

    UART_Type *const base = uart_bases[instance];

    if (!UART_GetStatusFlag(base, UART_TX_DATA_REG_EMPTY))
    {
        return UART_RESULT_BUSY;
    }

    UART_Putchar(base, data);

    return UART_RESULT_OK;
}

Uart_Result Uart_TryReadByte(uint8_t instance, uint8_t *data)
{
    if ((instance >= UART_INSTANCE_COUNT) || !ready[instance] || (data == NULL))
    {
        return UART_RESULT_INVALID;
    }

    UART_Type *const base = uart_bases[instance];
    const uint32_t error_mask = UART_RX_OVERRUN | UART_FRAME_ERR | UART_NOISE_DETECT | UART_PARITY_ERR;
    const uint32_t errors = base->INTF & error_mask;

    if (errors != 0U)
    {
        /* 丢弃错误字节；只清除本次观测到的 W1C 错误位。 */
        if (UART_GetStatusFlag(base, UART_RX_DATA_REG_FULL))
        {
            uint8_t discarded;
            UART_Getchar8(base, &discarded);
        }

        (void)UART_ClearStatusFlag(base, (uart_status_flag_t)errors);

        if ((errors & UART_RX_OVERRUN) != 0U)
        {
            return UART_RESULT_OVERRUN;
        }

        if ((errors & UART_FRAME_ERR) != 0U)
        {
            return UART_RESULT_FRAMING;
        }

        if ((errors & UART_NOISE_DETECT) != 0U)
        {
            return UART_RESULT_NOISE;
        }

        return UART_RESULT_PARITY;
    }

    if (!UART_GetStatusFlag(base, UART_RX_DATA_REG_FULL))
    {
        return UART_RESULT_BUSY;
    }

    if (uart_states[instance].bitCountPerChar == UART_7_BITS_PER_CHAR)
    {
        UART_Getchar7(base, data);
    }
    else
    {
        UART_Getchar8(base, data);
    }

    return UART_RESULT_OK;
}

Uart_Result Uart_TxStatus(uint8_t instance)
{
    if ((instance >= UART_INSTANCE_COUNT) || !ready[instance])
    {
        return UART_RESULT_INVALID;
    }

    return UART_GetStatusFlag(uart_bases[instance], UART_TX_COMPLETE) ? UART_RESULT_OK : UART_RESULT_BUSY;
}
