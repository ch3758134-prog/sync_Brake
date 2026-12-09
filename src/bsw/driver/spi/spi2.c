/**
 * @file spi2.c
 * @brief SPI2 同步发送，复用官方 SDK，有限轮询并锁存传输故障。
 */

#include "spi2.h"

#include <stddef.h>

#include "bs_clock.h"
#include "interrupt.h"
#include "timebase.h"
#include "pins_driver.h"
#include "spi_hw_access.h"

#define SPI2_TIMEOUT_MS (20U)
#define SPI2_POLL_LIMIT (100000U)
#define SPI2_MAX_BYTES  (132U)

/* SPI2 由 LCD 独占；只在主循环调用，失败后不继续发送。 */
static bool ready;

static bool InitPin(Gpio_Port gpio_port, uint8_t pin, uint8_t mux)
{
    PCTRL_Type *const pin_bases[] = PCTRL_BASE_PTRS;
    GPIO_Type *const gpio_bases[] = GPIO_BASE_PTRS;
    PCTRL_Type *const port = pin_bases[gpio_port];
    const pin_settings_config_t config =
    {
        .base = port,
        .pinPortIdx = pin,
        .pullConfig = PCTRL_INTERNAL_PULL_NOT_ENABLED,
        .rateSelect = PCTRL_SLOW_SLEW_RATE,
        .driveSelect = PCTRL_LOW_DRIVE_STRENGTH,
        .mux = (port_mux_t)BOARD_SPI2_MUX,
        .intConfig = PCTRL_DMA_INT_DISABLED,
        .clearIntFlag = true,
        .gpioBase = gpio_bases[gpio_port],
        .direction = GPIO_UNSPECIFIED_DIRECTION
    };

    return (PINS_DRV_Init(1U, &config) == STATUS_SUCCESS) &&
           ((port->PCR[pin] & PCTRL_PCR_MUX_MASK) == PCTRL_PCR_MUX(BOARD_SPI2_MUX));
}

bool Spi2_Init(const Spi2_Config *config)
{
    if (ready || (config == NULL) || ((unsigned)config->port > GPIO_PORT_E) ||
        (config->sck >= 32U) || (config->sout >= 32U) || (config->sck == config->sout) ||
        (config->mux > 7U) || (config->baud_hz == 0U) || !Interrupt_CanWait() || !Timebase_IsReady() ||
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

    if (SPI_SetBaudRate(SPI2, BOARD_SPI2_BAUD_HZ, BOARD_SPI2_CLOCK_HZ, &prescale) !=
        BOARD_SPI2_BAUD_HZ)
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

    if (!LcdSpiPinInit(BOARD_SPI2_SCK_PIN) || !LcdSpiPinInit(BOARD_SPI2_SOUT_PIN))
    {
        SPI_Init(SPI2);
        return false;
    }

    ready = true;

    return true;
}

static bool WaitFlag(spi_status_flag_t flag, bool expected, uint32_t started_ms)
{
    for (uint32_t poll = 0U; poll < SPI2_POLL_LIMIT; ++poll)
    {
        if (SPI_GetStatusFlag(SPI2, SPI_TRANSMIT_ERROR) ||
            SPI_GetStatusFlag(SPI2, SPI_RECEIVE_ERROR) ||
            Timebase_Elapsed(started_ms, SPI2_TIMEOUT_MS))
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

bool Spi2_Write(const uint8_t *data, uint16_t length)
{
    if (!ready || !Interrupt_CanWait() || (data == NULL) ||
        (length == 0U) || (length > SPI2_MAX_BYTES))
    {
        return false;
    }

    const uint32_t started_ms = Timebase_NowMs();
    bool sent = true;

    /* LCD 无读回；逐字节排空 MCU RX，防止 FIFO 溢出。 */
    for (uint16_t index = 0U; sent && (index < length); ++index)
    {
        sent = WaitFlag(SPI_TX_DATA_FLAG, true, started_ms);

        if (sent)
        {
            SPI_WriteData(SPI2, data[index]);
            sent = WaitFlag(SPI_RX_DATA_FLAG, true, started_ms);

            if (sent)
            {
                (void)SPI_ReadData(SPI2);
            }
        }
    }

    /* FIFO 空不等于线上的末位已发送，等待 BUSY 解除再返回。 */
    if (!sent || !WaitFlag(SPI_MODULE_BUSY, false, started_ms))
    {
        ready = false;
        SPI_Init(SPI2);
        return false;
    }

    return true;
}
