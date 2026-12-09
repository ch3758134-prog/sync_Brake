/**
 * @file board.c
 * @brief 板级初始化顺序、按键逻辑电平转换及共享 GPIO IRQ 分派。
 */

#include "board.h"

#include <stddef.h>

#include "board_cfg.h"
#include "interrupt.h"
#include "timer.h"
#include "timebase.h"

#if BOARD_LCD_HARDWARE_SPI
#include "pins_driver.h"
#include "spi_hw_access.h"

#define LCD_SPI_TIMEOUT_MS (20U)
#define LCD_SPI_POLL_LIMIT (100000U)
#define LCD_SPI_MAX_BYTES  (132U)

/* SPI2 由 LCD 独占；只在主循环调用，失败后不继续发送。 */
static bool lcd_spi_ready;

static bool LcdSpiPinInit(uint8_t pin)
{
    PCTRL_Type *const pin_bases[] = PCTRL_BASE_PTRS;
    GPIO_Type *const gpio_bases[] = GPIO_BASE_PTRS;
    PCTRL_Type *const port = pin_bases[GPIO_PORT_C];
    const pin_settings_config_t config =
    {
        .base = port,
        .pinPortIdx = pin,
        .pullConfig = PCTRL_INTERNAL_PULL_NOT_ENABLED,
        .rateSelect = PCTRL_SLOW_SLEW_RATE,
        .driveSelect = PCTRL_LOW_DRIVE_STRENGTH,
        .mux = (port_mux_t)BOARD_LCD_SPI_MUX,
        .intConfig = PCTRL_DMA_INT_DISABLED,
        .clearIntFlag = true,
        .gpioBase = gpio_bases[GPIO_PORT_C],
        .direction = GPIO_UNSPECIFIED_DIRECTION
    };

    return (PINS_DRV_Init(1U, &config) == STATUS_SUCCESS) &&
           ((port->PCR[pin] & PCTRL_PCR_MUX_MASK) == PCTRL_PCR_MUX(BOARD_LCD_SPI_MUX));
}

bool Board_LcdSpiInit(void)
{
    if (lcd_spi_ready || !Interrupt_CanWait() || !Timebase_IsReady() ||
        !Clock_EnablePeripheral(CLOCK_PERIPHERAL_SPI2))
    {
        return false;
    }

    SPI_Init(SPI2);

    if ((SPI_SetMasterSlaveMode(SPI2, SPI_MASTER) != STATUS_SUCCESS) ||
        (SPI_SetPinConfigMode(SPI2, SPI_SDI_IN_SDO_OUT, SPI_DATA_OUT_RETAINED, true) != STATUS_SUCCESS) ||
        (SPI_SetPcsPolarityMode(SPI2, SPI_PCS0, SPI_ACTIVE_LOW) != STATUS_SUCCESS))
    {
        return false;
    }

    uint32_t prescale = 0U;

    if (SPI_SetBaudRate(SPI2, BOARD_LCD_SPI_BAUD_HZ, BOARD_LCD_SPI_CLOCK_HZ, &prescale) !=
        BOARD_LCD_SPI_BAUD_HZ)
    {
        return false;
    }

    SPI_SetFlushFifoCmd(SPI2, true, true);
    SPI_SetTxWatermarks(SPI2, 0U);
    SPI_SetRxWatermarks(SPI2, 0U);
    SPI_SetSamplingPoint(SPI2, true);

    if (SPI_ClearStatusFlag(SPI2, SPI_ALL_STATUS) != STATUS_SUCCESS)
    {
        return false;
    }

    /* 内部 PCS 不复用到引脚；实际 CS/A0 仍由 ST7565R 控制。 */
    const spi_tx_cmd_config_t command =
    {
        .frameSize = 8U,
        .width = SPI_SINGLE_BIT_XFER,
        .whichPcs = SPI_PCS0,
        .preDiv = prescale,
        .clkPhase = SPI_CLOCK_PHASE_1ST_EDGE,
        .clkPolarity = SPI_SCK_ACTIVE_HIGH
    };

    /* 按 SDK MasterConfigureBus 顺序先使能，再写 TXCFG。 */
    SPI_Enable(SPI2);
    SPI_SetTxCommandReg(SPI2, &command);

    if (!LcdSpiPinInit(BOARD_LCD_SPI_SCK_PIN) || !LcdSpiPinInit(BOARD_LCD_SPI_SOUT_PIN))
    {
        SPI_Init(SPI2);
        return false;
    }

    lcd_spi_ready = true;

    return true;
}

static bool LcdSpiWait(spi_status_flag_t flag, bool expected, uint32_t started_ms)
{
    for (uint32_t poll = 0U; poll < LCD_SPI_POLL_LIMIT; ++poll)
    {
        if (SPI_GetStatusFlag(SPI2, SPI_TRANSMIT_ERROR) ||
            SPI_GetStatusFlag(SPI2, SPI_RECEIVE_ERROR) ||
            Timebase_Elapsed(started_ms, LCD_SPI_TIMEOUT_MS))
        {
            return false;
        }

        if (SPI_GetStatusFlag(SPI2, flag) == expected)
        {
            return true;
        }
    }

    return false;
}

bool Board_LcdSpiWrite(const uint8_t *data, uint16_t length)
{
    if (!lcd_spi_ready || !Interrupt_CanWait() || (data == NULL) ||
        (length == 0U) || (length > LCD_SPI_MAX_BYTES))
    {
        return false;
    }

    const uint32_t started_ms = Timebase_NowMs();
    bool sent = true;

    /* LCD 无读回；逐字节排空 MCU RX，防止 FIFO 溢出。 */
    for (uint16_t index = 0U; sent && (index < length); ++index)
    {
        sent = LcdSpiWait(SPI_TX_DATA_FLAG, true, started_ms);

        if (sent)
        {
            SPI_WriteData(SPI2, data[index]);
            sent = LcdSpiWait(SPI_RX_DATA_FLAG, true, started_ms);

            if (sent)
            {
                (void)SPI_ReadData(SPI2);
            }
        }
    }

    /* FIFO 空不等于线上的末位已发送，等待 BUSY 解除再返回。 */
    if (!sent || !LcdSpiWait(SPI_MODULE_BUSY, false, started_ms))
    {
        lcd_spi_ready = false;
        SPI_Init(SPI2);
        return false;
    }

    return true;
}
#endif

/* GPIO ISR 唯一写入；主循环读取对齐的 32 位计数。 */
static volatile uint32_t key1_edges;

void GPIO_IRQHandler(void);

Board_InitResult Board_Init(void)
{
    if (!Clock_Init(&Board_ClockConfig))
    {
        return BOARD_INIT_CLOCK_ERROR;
    }

    if (!Gpio_Init(Board_GpioConfig, BOARD_GPIO_COUNT))
    {
        return BOARD_INIT_GPIO_ERROR;
    }

    if (!Interrupt_CanWait() || !Timer_Init(BOARD_TIMER_PRIORITY) ||
        !Timebase_Init(BOARD_TIMEBASE_CHANNEL))
    {
        return BOARD_INIT_TIMER_ERROR;
    }

    /* 仅 SW1 使用 GPIO IRQ，SW2 由主循环读取。 */
    if (!Interrupt_Configure(INTERRUPT_GPIO, BOARD_GPIO_PRIORITY) ||
        !Gpio_ConfigureEdge(BOARD_KEY1, GPIO_EDGE_FALLING))
    {
        return BOARD_INIT_IRQ_ERROR;
    }

    Interrupt_Enable(INTERRUPT_GPIO);

    return BOARD_INIT_OK;
}

uint32_t Board_Key1EdgeCount(void)
{
    return key1_edges;
}

/** @brief 将物理低电平转换为板级按下状态。 */
static bool ReadKey(uint8_t channel, bool *pressed)
{
    bool high;

    if ((pressed == NULL) || !Gpio_Read(channel, &high))
    {
        return false;
    }

    *pressed = !high;

    return true;
}

bool Board_ReadKey1(bool *pressed)
{
    return ReadKey(BOARD_KEY1, pressed);
}

bool Board_ReadKey2(bool *pressed)
{
    return ReadKey(BOARD_KEY2, pressed);
}

/** @brief 消费 SW1 的边沿事件；消抖和业务状态处理留在主循环。 */
void GPIO_IRQHandler(void)
{
    if (Gpio_TakeEdge(BOARD_KEY1))
    {
        ++key1_edges;
    }
}
