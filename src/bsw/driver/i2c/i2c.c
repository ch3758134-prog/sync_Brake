/**
 * @file i2c.c
 * @brief 基于云途 SDK 的 I2C 主机传输、期限及失败清理。
 */

#include "i2c.h"

#include <stddef.h>

#include "bs_clock.h"
#include "i2c_driver.h"
#include "i2c_hw_access.h"
#include "interrupt.h"
#include "interrupt_manager.h"
#include "pins_driver.h"
#include "timebase.h"

#define I2C_MAX_TRANSFER_SIZE (256U)
#define I2C_MAX_TIMEOUT_MS    (1000U)

/* 时间基准停滞时的额外循环上限，不是独立精确的硬件超时。 */
#define I2C_MAX_STAGNANT_POLLS (1000000U)

static I2C_Type *const i2c_bases[] = I2C_BASE_PTRS;
static const IRQn_Type i2c_irqs[] = I2C_MASTER_IRQS;
static GPIO_Type *const gpio_bases[] = GPIO_BASE_PTRS;
static PCTRL_Type *const pin_bases[] = PCTRL_BASE_PTRS;

/* SDK 持有状态对象地址，只有本模块可初始化或释放实例。 */
static i2c_master_state_t states[I2C_INSTANCE_COUNT];
static bool ready[I2C_INSTANCE_COUNT];
static I2c_Phase phases[I2C_INSTANCE_COUNT];
static bool software[I2C_INSTANCE_COUNT];
static I2c_Config soft_config[I2C_INSTANCE_COUNT];
static uint32_t soft_delay[I2C_INSTANCE_COUNT];
static I2c_InitDiagnostic init_diagnostic;

typedef struct
{
    uint32_t start_ms;
    uint32_t last_ms;
    uint32_t stagnant_polls;
    uint32_t timeout_ms;
} TransferDeadline;

static bool ValidPin(const I2c_Pin *pin)
{
    return ((unsigned)pin->port < (sizeof(gpio_bases) / sizeof(gpio_bases[0]))) &&
           (pin->pin < PCTRL_PCR_COUNT) && (pin->mux >= 2U) && (pin->mux <= 7U);
}

static bool InitPin(const I2c_Pin *pin, bool gpio_mode)
{
    GPIO_Type *const gpio = gpio_bases[pin->port];
    PCTRL_Type *const port = pin_bases[pin->port];

    /* LE0 无通用 GPIO 开漏位；模拟模式先释放方向，输出锁存始终为低。 */
    if (gpio_mode)
    {
        PINS_DRV_SetPinDirection(gpio, pin->pin, GPIO_INPUT_DIRECTION);
        (void)PINS_DRV_GetPortIntFlag(gpio);
        PINS_DRV_ClearPins(gpio, UINT32_C(1) << pin->pin);
    }
    const pin_settings_config_t config =
    {
        .base = port,
        .pinPortIdx = pin->pin,
        .pullConfig = PCTRL_INTERNAL_PULL_NOT_ENABLED,
        .rateSelect = PCTRL_SLOW_SLEW_RATE,
        .driveSelect = PCTRL_LOW_DRIVE_STRENGTH,
        .mux = gpio_mode ? PCTRL_MUX_AS_GPIO : (port_mux_t)pin->mux,
        .intConfig = PCTRL_DMA_INT_DISABLED,
        .clearIntFlag = true,
        .gpioBase = gpio,
        .direction = gpio_mode ? GPIO_INPUT_DIRECTION : GPIO_UNSPECIFIED_DIRECTION
    };

    if ((PINS_DRV_Init(1U, &config) != STATUS_SUCCESS) ||
        ((port->PCR[pin->pin] & PCTRL_PCR_MUX_MASK) != PCTRL_PCR_MUX(config.mux)))
    {
        return false;
    }

    /* SCL 和 SDA 都需要输入通路，保留同端口其他引脚配置。 */
    const uint32_t mask = UINT32_C(1) << pin->pin;
    PINS_DRV_SetPortInputDisable(gpio, PINS_DRV_GetPortInputDisable(gpio) & ~mask);

    return (PINS_DRV_GetPortInputDisable(gpio) & mask) == 0U;
}

/* 低电平用 GPIO 输出0，高电平只切换为输入，由外部上拉产生。 */
static void SoftLine(const I2c_Pin *pin, bool release)
{
    const uint32_t lock = Interrupt_Lock();
    PINS_DRV_SetPinDirection(gpio_bases[pin->port], pin->pin,
                             release ? GPIO_INPUT_DIRECTION : GPIO_OUTPUT_DIRECTION);
    Interrupt_Unlock(lock);
}

static bool SoftHigh(const I2c_Pin *pin)
{
    return PINS_DRV_ReadPin(gpio_bases[pin->port], pin->pin) != 0U;
}

/* 每次 NOP 至少一个内核周期，循环开销只延长时间；实际速率须测量。 */
static void SoftDelay(uint8_t instance)
{
    for (uint32_t count = 0U; count < soft_delay[instance]; ++count)
    {
        __NOP();
    }
}

/* 仅采集回读，不主动拉低总线。 */
static uint8_t SoftLevels(const I2c_Config *config)
{
    return (uint8_t)((SoftHigh(&config->scl) ? 1U : 0U) | (SoftHigh(&config->sda) ? 2U : 0U));
}

static void CapturePins(const I2c_Config *config)
{
    const I2c_Pin *pins[] = {&config->scl, &config->sda};
    init_diagnostic.input_enabled = 0U;
    init_diagnostic.output_enabled = 0U;
    init_diagnostic.output_latch = 0U;

    for (uint8_t index = 0U; index < 2U; ++index)
    {
        const I2c_Pin *pin = pins[index];
        GPIO_Type *const gpio = gpio_bases[pin->port];
        const uint32_t mask = UINT32_C(1) << pin->pin;
        const uint8_t flag = (uint8_t)(1U << index);
        const uint8_t mux = (uint8_t)((pin_bases[pin->port]->PCR[pin->pin] & PCTRL_PCR_MUX_MASK) >>
                                      PCTRL_PCR_MUX_SHIFT);

        if (index == 0U)
        {
            init_diagnostic.scl_mux = mux;
        }
        else
        {
            init_diagnostic.sda_mux = mux;
        }

        if ((PINS_DRV_GetPortInputDisable(gpio) & mask) == 0U)
        {
            init_diagnostic.input_enabled |= flag;
        }

        if ((PINS_DRV_GetPinsDirection(gpio) & mask) != 0U)
        {
            init_diagnostic.output_enabled |= flag;
        }

        if ((PINS_DRV_GetPinsOutput(gpio) & mask) != 0U)
        {
            init_diagnostic.output_latch |= flag;
        }
    }
}

/* 使用已有毫秒时基；循环上限防止时基失效时无限等待。 */
static bool SoftSettle(void)
{
    const uint32_t start = Timebase_NowMs();

    for (uint32_t poll = 0U; poll < I2C_MAX_STAGNANT_POLLS; ++poll)
    {
        if (Timebase_Elapsed(start, 3U))
        {
            return true;
        }
    }

    return false;
}

static void SoftPull(const I2c_Config *config, port_pull_config_t pull)
{
    PINS_DRV_SetPullSel(pin_bases[config->scl.port], config->scl.pin, pull);
    PINS_DRV_SetPullSel(pin_bases[config->sda.port], config->sda.pin, pull);
}

static bool SoftInit(const I2c_Config *config, uint32_t core_hz)
{
    const uint8_t instance = config->instance;

    init_diagnostic.stage = 3U;

    if (!InitPin(&config->scl, true))
    {
        CapturePins(config);
        return false;
    }

    init_diagnostic.stage = 4U;

    if (!InitPin(&config->sda, true))
    {
        CapturePins(config);
        return false;
    }

    soft_config[instance] = *config;
    /* 最小半周期5us，保守低速台架验证，不承诺精确100kHz。 */
    soft_delay[instance] = (core_hz + 199999U) / 200000U;
    init_diagnostic.stage = 5U;
    CapturePins(config);
    init_diagnostic.initial_levels = SoftLevels(config);

    if (!SoftSettle())
    {
        return false;
    }

    init_diagnostic.settled_levels = SoftLevels(config);

    if ((init_diagnostic.scl_mux != 1U) || (init_diagnostic.sda_mux != 1U) ||
        (init_diagnostic.input_enabled != 3U) || (init_diagnostic.output_enabled != 0U) ||
        (init_diagnostic.output_latch != 0U))
    {
        return false;
    }

    if (init_diagnostic.settled_levels != 3U)
    {
        /* 弱上拉仅用于区分悬空/被拉低；诊断后恢复无内部上拉。 */
        SoftPull(config, PCTRL_INTERNAL_PULL_UP_ENABLED);
        const bool settled = SoftSettle();

        if (settled)
        {
            init_diagnostic.weak_pull_levels = SoftLevels(config);
        }

        SoftPull(config, PCTRL_INTERNAL_PULL_NOT_ENABLED);

        if (SoftSettle())
        {
            init_diagnostic.restored_levels = SoftLevels(config);
        }

        return false;
    }

    init_diagnostic.stage = 6U;
    software[instance] = true;
    ready[instance] = true;
    return true;
}

/* SDK Deinit 清除内部状态指针并执行 IPC 模块复位。
 * 先屏蔽本实例 IRQ，确保返回后 ISR 不再访问调用方缓冲。
 */
static void Release(uint8_t instance)
{
    if (software[instance])
    {
        SoftLine(&soft_config[instance].sda, true);
        SoftLine(&soft_config[instance].scl, true);
        ready[instance] = false;
        software[instance] = false;
        return;
    }

    const uint32_t irq_state = Interrupt_Lock();

    INT_SYS_DisableIRQ(i2c_irqs[instance]);
    (void)I2C_DRV_MasterDeinit(instance);
    INT_SYS_ClearPending(i2c_irqs[instance]);
    ready[instance] = false;

    Interrupt_Unlock(irq_state);
}

bool I2c_Init(const I2c_Config *config)
{
    init_diagnostic = (I2c_InitDiagnostic)
    {
        1U, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, UINT32_MAX, UINT32_MAX, UINT32_MAX
    };

    if ((config == NULL) || (config->instance >= I2C_INSTANCE_COUNT) ||
        !ValidPin(&config->scl) || !ValidPin(&config->sda) ||
        ((config->scl.port == config->sda.port) && (config->scl.pin == config->sda.pin)) ||
        ((config->baud_rate_hz != 100000U) && (config->baud_rate_hz != 400000U)) ||
        (config->irq_priority >= (1U << FEATURE_NVIC_PRIO_BITS)) || !Interrupt_CanWait())
    {
        return false;
    }

    const uint8_t instance = config->instance;
    const Clock_Peripheral clock = (Clock_Peripheral)(CLOCK_PERIPHERAL_I2C0 + instance);

    Clock_Frequencies frequencies;
    init_diagnostic.stage = 2U;

    /* SDK 初始化的空闲检查要求 core/input 的整数比非零。 */
    if (ready[instance] || !Clock_Read(&frequencies) || (frequencies.core_hz < 12000000U) ||
        !Clock_EnablePeripheral(CLOCK_PERIPHERAL_GPIO))
    {
        return false;
    }

    if (config->software_mode)
    {
        return SoftInit(config, frequencies.core_hz);
    }

    if (!Clock_EnablePeripheral(clock))
    {
        return false;
    }

    init_diagnostic.stage = 3U;

    if (!InitPin(&config->scl, false))
    {
        CapturePins(config);
        return false;
    }

    init_diagnostic.stage = 4U;

    if (!InitPin(&config->sda, false))
    {
        CapturePins(config);
        return false;
    }

    i2c_master_user_config_t sdk_config = {0};
    I2C_DRV_MasterGetDefaultConfig(&sdk_config);
    sdk_config.baudRate = config->baud_rate_hz;
    sdk_config.operatingMode = (config->baud_rate_hz == 100000U) ? I2C_STANDARD_MODE : I2C_FAST_MODE;
    sdk_config.transferType = I2C_USING_INTERRUPTS;

    /* SDK MasterInit 会使能 NVIC；初始化完成后才允许本实例响应。 */
    const uint32_t irq_state = Interrupt_Lock();
    INT_SYS_DisableIRQ(i2c_irqs[instance]);
    INT_SYS_ClearPending(i2c_irqs[instance]);
    INT_SYS_SetPriority(i2c_irqs[instance], config->irq_priority);
    init_diagnostic.stage = 7U;
    const status_t status = I2C_DRV_MasterInit(instance, &sdk_config, &states[instance]);
    INT_SYS_DisableIRQ(i2c_irqs[instance]);
    INT_SYS_ClearPending(i2c_irqs[instance]);
    Interrupt_Unlock(irq_state);

    init_diagnostic.sdk_status = (uint32_t)status;

    if (status != STATUS_SUCCESS)
    {
        /* 在 SDK Deinit 复位模块之前保存现场，不切换复用、不驱动总线。 */
        init_diagnostic.master_status = i2c_bases[instance]->MSTS;
        CapturePins(config);
        init_diagnostic.initial_levels = SoftLevels(config);
        Release(instance);
        return false;
    }

    init_diagnostic.stage = 8U;
    i2c_baud_rate_params_t actual = {0};
    I2C_DRV_MasterGetBaudRate(instance, &actual);

    /* SetBaudRate 扣除滤波延迟，而 GetBaudRate 忽略该延迟。
     * 仅检查推算值是否接近目标，不能据此验收实际 SCL 上限。
     */
    if ((actual.baudRate < (config->baud_rate_hz * 9U / 10U)) ||
        (actual.baudRate > (config->baud_rate_hz * 11U / 10U)) ||
        (INT_SYS_GetPriority(i2c_irqs[instance]) != config->irq_priority))
    {
        init_diagnostic.master_status = i2c_bases[instance]->MSTS;
        init_diagnostic.actual_baud_hz = actual.baudRate;
        init_diagnostic.actual_irq_priority = (uint8_t)INT_SYS_GetPriority(i2c_irqs[instance]);
        CapturePins(config);
        init_diagnostic.initial_levels = SoftLevels(config);
        Release(instance);
        return false;
    }

    init_diagnostic.stage = 6U;
    ready[instance] = true;
    INT_SYS_EnableIRQ(i2c_irqs[instance]);

    return true;
}

static I2c_Result MapStatus(status_t status)
{
    switch (status)
    {
        case STATUS_SUCCESS:
            return I2C_RESULT_OK;
        case STATUS_BUSY:
        case STATUS_I2C_BUS_BUSY:
            return I2C_RESULT_BUSY;
        case STATUS_I2C_RECEIVED_NACK:
            return I2C_RESULT_NACK;
        case STATUS_TIMEOUT:
        case STATUS_I2C_LINE_LOW_TIMEOUT:
            return I2C_RESULT_TIMEOUT;
        case STATUS_I2C_ARBITRATION_LOST:
            return I2C_RESULT_ARBITRATION_LOST;
        default:
            return I2C_RESULT_ERROR;
    }
}

static bool Expired(TransferDeadline *deadline)
{
    const uint32_t now = Timebase_NowMs();

    if (now != deadline->last_ms)
    {
        deadline->last_ms = now;
        deadline->stagnant_polls = 0U;
    }
    else
    {
        ++deadline->stagnant_polls;
    }

    return ((uint32_t)(now - deadline->start_ms) >= deadline->timeout_ms) ||
           (deadline->stagnant_polls >= I2C_MAX_STAGNANT_POLLS);
}

/* 释放 SCL 后等待实际高电平，支持从机时钟延展并共享整次传输期限。 */
static I2c_Result SoftRaiseClock(uint8_t instance, TransferDeadline *deadline)
{
    const I2c_Pin *scl = &soft_config[instance].scl;
    SoftLine(scl, true);

    do
    {
        if (Expired(deadline))
        {
            return I2C_RESULT_TIMEOUT;
        }

        if (SoftHigh(scl))
        {
            return I2C_RESULT_OK;
        }
    } while (true);
}

static I2c_Result SoftStart(uint8_t instance, TransferDeadline *deadline)
{
    const I2c_Config *config = &soft_config[instance];
    SoftLine(&config->sda, true);
    SoftDelay(instance);
    I2c_Result result = SoftRaiseClock(instance, deadline);

    if (result != I2C_RESULT_OK)
    {
        return result;
    }

    SoftDelay(instance);

    if (!SoftHigh(&config->sda))
    {
        return I2C_RESULT_ARBITRATION_LOST;
    }

    SoftLine(&config->sda, false);
    SoftDelay(instance);
    SoftLine(&config->scl, false);
    return I2C_RESULT_OK;
}

static I2c_Result SoftStop(uint8_t instance, TransferDeadline *deadline)
{
    const I2c_Config *config = &soft_config[instance];
    SoftLine(&config->scl, false);
    SoftLine(&config->sda, false);
    SoftDelay(instance);
    I2c_Result result = SoftRaiseClock(instance, deadline);

    if (result != I2C_RESULT_OK)
    {
        return result;
    }

    SoftDelay(instance);
    SoftLine(&config->sda, true);
    SoftDelay(instance);
    return SoftHigh(&config->sda) ? I2C_RESULT_OK : I2C_RESULT_BUSY;
}

/* UM10204 §3.1.16：启动时单主机总线清除。禁止在正常传输中抢占总线。 */
I2c_Result I2c_RecoverBus(const I2c_Config *config, uint8_t *pulses)
{
    if (pulses == NULL)
    {
        return I2C_RESULT_INVALID;
    }

    *pulses = 0U;

    if ((config == NULL) || (config->instance >= I2C_INSTANCE_COUNT) ||
        !ValidPin(&config->scl) || !ValidPin(&config->sda) ||
        ((config->scl.port == config->sda.port) && (config->scl.pin == config->sda.pin)))
    {
        return I2C_RESULT_INVALID;
    }

    const uint8_t instance = config->instance;
    Clock_Frequencies frequencies;

    if (ready[instance] || !Timebase_IsReady() || !Interrupt_CanWait() ||
        !Clock_Read(&frequencies) || (frequencies.core_hz < 12000000U) ||
        !Clock_EnablePeripheral(CLOCK_PERIPHERAL_GPIO))
    {
        return I2C_RESULT_NOT_READY;
    }

    if (!InitPin(&config->scl, true) || !InitPin(&config->sda, true))
    {
        return I2C_RESULT_ERROR;
    }

    soft_config[instance] = *config;
    soft_delay[instance] = (frequencies.core_hz + 199999U) / 200000U;

    if (!SoftSettle())
    {
        return I2C_RESULT_TIMEOUT;
    }

    const uint32_t now = Timebase_NowMs();
    TransferDeadline deadline = {now, now, 0U, 20U};
    I2c_Result result = SoftRaiseClock(instance, &deadline);

    if (result == I2C_RESULT_OK)
    {
        /* SDA 保持释放；只在 SDA 低时发时钟，不超过9次。 */
        while (!SoftHigh(&config->sda) && (*pulses < 9U))
        {
            SoftLine(&config->scl, false);
            SoftDelay(instance);
            ++(*pulses);
            result = SoftRaiseClock(instance, &deadline);

            if (result != I2C_RESULT_OK)
            {
                break;
            }

            SoftDelay(instance);
        }

        if (result == I2C_RESULT_OK)
        {
            if (!SoftHigh(&config->sda))
            {
                result = I2C_RESULT_BUSY;
            }
            else if (*pulses != 0U)
            {
                result = SoftStop(instance, &deadline);
            }
        }
    }

    SoftLine(&config->sda, true);
    SoftLine(&config->scl, true);

    if (result == I2C_RESULT_OK)
    {
        if (!SoftSettle())
        {
            result = I2C_RESULT_TIMEOUT;
        }
        else if (SoftLevels(config) != 3U)
        {
            result = I2C_RESULT_BUSY;
        }
    }

    return result;
}

/* 输出位和 ACK/NACK 均保持开漏；发送1时校验 SDA 没有被外部拉低。 */
static I2c_Result SoftWriteBit(uint8_t instance, bool high, TransferDeadline *deadline)
{
    const I2c_Config *config = &soft_config[instance];
    SoftLine(&config->sda, high);
    SoftDelay(instance);
    I2c_Result result = SoftRaiseClock(instance, deadline);

    if (result != I2C_RESULT_OK)
    {
        return result;
    }

    SoftDelay(instance);

    if (high && !SoftHigh(&config->sda))
    {
        return I2C_RESULT_ARBITRATION_LOST;
    }

    SoftLine(&config->scl, false);
    return I2C_RESULT_OK;
}

static I2c_Result SoftReadBit(uint8_t instance, bool *high, TransferDeadline *deadline)
{
    const I2c_Config *config = &soft_config[instance];
    SoftLine(&config->sda, true);
    SoftDelay(instance);
    I2c_Result result = SoftRaiseClock(instance, deadline);

    if (result != I2C_RESULT_OK)
    {
        return result;
    }

    SoftDelay(instance);
    *high = SoftHigh(&config->sda);
    SoftLine(&config->scl, false);
    return I2C_RESULT_OK;
}

static I2c_Result SoftWriteByte(uint8_t instance, uint8_t value, TransferDeadline *deadline)
{
    for (uint8_t bit = 0U; bit < 8U; ++bit)
    {
        I2c_Result result = SoftWriteBit(instance, (value & 0x80U) != 0U, deadline);

        if (result != I2C_RESULT_OK)
        {
            return result;
        }

        value = (uint8_t)(value << 1U);
    }

    bool nack;
    I2c_Result result = SoftReadBit(instance, &nack, deadline);

    if (result != I2C_RESULT_OK)
    {
        return result;
    }

    return nack ? I2C_RESULT_NACK : I2C_RESULT_OK;
}

static I2c_Result SoftReadByte(uint8_t instance, uint8_t *out, bool last, TransferDeadline *deadline)
{
    uint8_t value = 0U;

    for (uint8_t bit = 0U; bit < 8U; ++bit)
    {
        bool high;
        I2c_Result result = SoftReadBit(instance, &high, deadline);

        if (result != I2C_RESULT_OK)
        {
            return result;
        }

        value = (uint8_t)((value << 1U) | (high ? 1U : 0U));
    }

    I2c_Result result = SoftWriteBit(instance, last, deadline);

    if (result == I2C_RESULT_OK)
    {
        *out = value;
    }

    return result;
}

static I2c_Result SoftTransfer(uint8_t instance, uint8_t address,
                               const uint8_t *tx, uint16_t tx_size,
                               uint8_t *rx, uint16_t rx_size,
                               TransferDeadline *deadline)
{
    const I2c_Config *config = &soft_config[instance];

    if (!SoftHigh(&config->scl) || !SoftHigh(&config->sda))
    {
        return I2C_RESULT_BUSY;
    }

    I2c_Result result = I2C_RESULT_OK;

    if (tx_size != 0U)
    {
        phases[instance] = I2C_PHASE_WRITE;
        result = SoftStart(instance, deadline);

        if (result == I2C_RESULT_OK)
        {
            result = SoftWriteByte(instance, (uint8_t)(address << 1U), deadline);
        }

        for (uint16_t index = 0U; (result == I2C_RESULT_OK) && (index < tx_size); ++index)
        {
            result = SoftWriteByte(instance, tx[index], deadline);
        }
    }

    if ((result == I2C_RESULT_OK) && (rx_size != 0U))
    {
        phases[instance] = I2C_PHASE_READ;
        result = SoftStart(instance, deadline);

        if (result == I2C_RESULT_OK)
        {
            result = SoftWriteByte(instance, (uint8_t)((address << 1U) | 1U), deadline);
        }

        for (uint16_t index = 0U; (result == I2C_RESULT_OK) && (index < rx_size); ++index)
        {
            result = SoftReadByte(instance, &rx[index], (index + 1U) == rx_size, deadline);
        }
    }

    /* NACK 仍正常结束事务；仲裁丢失或超时只释放线路，不抢占总线。 */
    if ((result == I2C_RESULT_OK) || (result == I2C_RESULT_NACK))
    {
        const I2c_Result stop = SoftStop(instance, deadline);

        if (stop != I2C_RESULT_OK)
        {
            result = stop;
        }
    }

    if (result == I2C_RESULT_OK)
    {
        phases[instance] = I2C_PHASE_COMPLETE;
    }
    else
    {
        Release(instance);
    }

    return result;
}

/* SDK 在 TX FIFO 清空时可能先报告成功，末尾 ACK/STOP 仍在总线上。
 * 因此除了 SDK 状态，还检查实际错误标志和最后的 STOP。
 */
static I2c_Result CurrentStatus(uint8_t instance)
{
    const uint32_t irq_state = Interrupt_Lock();
    const uint32_t flags = i2c_bases[instance]->MSTS;
    const status_t status = I2C_DRV_MasterGetTransferStatus(instance, NULL);
    Interrupt_Unlock(irq_state);

    if ((flags & I2C_MSTS_NACKIF_MASK) != 0U)
    {
        return I2C_RESULT_NACK;
    }

    if ((flags & I2C_MSTS_ARBIF_MASK) != 0U)
    {
        return I2C_RESULT_ARBITRATION_LOST;
    }

    if ((flags & I2C_MSTS_TOIF_MASK) != 0U)
    {
        return I2C_RESULT_TIMEOUT;
    }

    if ((flags & I2C_MSTS_OPERRIF_MASK) != 0U)
    {
        return I2C_RESULT_ERROR;
    }

    return MapStatus(status);
}

static I2c_Result WaitTransfer(uint8_t instance, TransferDeadline *deadline, bool stop)
{
    I2c_Result result;

    do
    {
        result = CurrentStatus(instance);

        if ((result != I2C_RESULT_OK) && (result != I2C_RESULT_BUSY))
        {
            return result;
        }

        if ((result == I2C_RESULT_OK) &&
            (!stop || (((i2c_bases[instance]->MSTS & I2C_MSTS_STOPIF_MASK) != 0U) &&
                       !I2C_Get_MasterBusBusyEvent(i2c_bases[instance]))))
        {
            /* STOP 到达后再取一次状态，避免遗漏最后一个 ACK/错误。 */
            return CurrentStatus(instance);
        }
    } while (!Expired(deadline));

    return I2C_RESULT_TIMEOUT;
}

I2c_Result I2c_Transfer(uint8_t instance, uint8_t address,
                        const uint8_t *tx, uint16_t tx_size,
                        uint8_t *rx, uint16_t rx_size,
                        uint32_t timeout_ms)
{
    if ((instance >= I2C_INSTANCE_COUNT) || (address < 0x08U) || (address > 0x77U) ||
        ((tx_size == 0U) && (rx_size == 0U)) ||
        ((tx_size != 0U) && (tx == NULL)) || ((rx_size != 0U) && (rx == NULL)) ||
        (tx_size > I2C_MAX_TRANSFER_SIZE) || (rx_size > I2C_MAX_TRANSFER_SIZE) ||
        (timeout_ms == 0U) || (timeout_ms > I2C_MAX_TIMEOUT_MS))
    {
        return I2C_RESULT_INVALID;
    }

    if (!ready[instance] || !Timebase_IsReady() || !Interrupt_CanWait())
    {
        return I2C_RESULT_NOT_READY;
    }

    phases[instance] = I2C_PHASE_BUS_IDLE;

    if (software[instance])
    {
        const uint32_t now = Timebase_NowMs();
        TransferDeadline deadline = {now, now, 0U, timeout_ms};
        return SoftTransfer(instance, address, tx, tx_size, rx, rx_size, &deadline);
    }

    I2C_Type *const base = i2c_bases[instance];

    if (I2C_Get_MasterBusBusyEvent(base))
    {
        return I2C_RESULT_BUSY;
    }

    /* STOP 为 W1C 位，只清除上一事务的 STOP 标志。 */
    base->MSTS = I2C_MSTS_STOPIF_MASK;
    I2C_DRV_MasterSetSlaveAddr(instance, address, false);

    const uint32_t now = Timebase_NowMs();
    TransferDeadline deadline = {now, now, 0U, timeout_ms};
    I2c_Result result = I2C_RESULT_OK;

    if (tx_size != 0U)
    {
        phases[instance] = I2C_PHASE_WRITE;
        result = MapStatus(I2C_DRV_MasterSendData(instance, tx, tx_size, rx_size == 0U));

        if (result == I2C_RESULT_OK)
        {
            result = WaitTransfer(instance, &deadline, rx_size == 0U);
        }
    }

    if ((result == I2C_RESULT_OK) && (rx_size != 0U))
    {
        /* 写阶段不发送 STOP；SDK 随后的读地址命令产生重复 START。 */
        const uint32_t irq_state = Interrupt_Lock();

        if (tx_size != 0U)
        {
            result = CurrentStatus(instance);
        }

        if (result == I2C_RESULT_OK)
        {
            phases[instance] = I2C_PHASE_READ;
            result = MapStatus(I2C_DRV_MasterReceiveData(instance, rx, rx_size, true));
        }

        Interrupt_Unlock(irq_state);

        if (result == I2C_RESULT_OK)
        {
            result = WaitTransfer(instance, &deadline, true);
        }
    }

    if (result != I2C_RESULT_OK)
    {
        /* SDK 不支持可靠的接收 abort；统一复位模块、释放缓冲引用。
         * 不自动发 SCL 恢复脉冲，不掩盖外部总线故障。
         */
        Release(instance);
    }

    if (result == I2C_RESULT_OK)
    {
        phases[instance] = I2C_PHASE_COMPLETE;
    }

    return result;
}

I2c_InitDiagnostic I2c_LastInitDiagnostic(void)
{
    return init_diagnostic;
}

I2c_Phase I2c_LastPhase(uint8_t instance)
{
    return (instance < I2C_INSTANCE_COUNT) ? phases[instance] : I2C_PHASE_NONE;
}

bool I2c_Deinit(uint8_t instance)
{
    if ((instance >= I2C_INSTANCE_COUNT) || !ready[instance] || !Interrupt_CanWait())
    {
        return false;
    }

    Release(instance);

    return true;
}
