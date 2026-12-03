/**
 * @file can.c
 * @brief 基于 SDK FlexCAN 的经典 CAN 邮箱收发。
 */

#include "can.h"

#include <stddef.h>

#include "bs_clock.h"
#include "clock_manager.h"
#include "flexcan_driver.h"
#include "flexcan_hw_access.h"
#include "interrupt.h"

#define CAN_INSTANCE (0U)
#define TX_MB        (0U)
#define RX_MB        (1U)

/* SDK 中断持有 RX 缓冲地址；主循环在传输完成后复制并重新挂接。 */
static flexcan_state_t state;
static flexcan_msgbuff_t rx_buffer;
static Can_Config active_config;
static bool attempted;
static bool ready;

static bool ValidId(uint32_t id, bool extended)
{
    return id <= (extended ? UINT32_C(0x1FFFFFFF) : UINT32_C(0x7FF));
}

static Can_Result MapStatus(status_t status)
{
    if (status == STATUS_SUCCESS)
    {
        return CAN_RESULT_OK;
    }

    return (status == STATUS_BUSY) ? CAN_RESULT_BUSY : CAN_RESULT_ERROR;
}

static Can_Result LocalStatus(void)
{
    if (!ready || !Interrupt_CanWait())
    {
        return CAN_RESULT_NOT_READY;
    }

    const uint32_t status = FLEXCAN_DRV_GetErrorStatus(CAN_INSTANCE);

    /* FLTCONF=2/3 表示 bus-off；不自动执行总线恢复。 */
    if (((status & CAN_ESR1_FLTCONF_MASK) >> CAN_ESR1_FLTCONF_SHIFT) >= 2U)
    {
        return CAN_RESULT_BUS_OFF;
    }

    return CAN_RESULT_OK;
}

bool Can_Init(const Can_Config *config)
{
    if (attempted || (config == NULL) || !Interrupt_CanWait() ||
        ((unsigned)config->mode > CAN_MODE_NORMAL) ||
        !ValidId(config->rx_id, config->rx_extended) ||
        ((config->bitrate_hz != 125000U) && (config->bitrate_hz != 250000U) &&
         (config->bitrate_hz != 500000U) && (config->bitrate_hz != 1000000U)) ||
        !Clock_EnablePeripheral(CLOCK_PERIPHERAL_CAN0))
    {
        return false;
    }

    uint32_t clock_hz;

    if (CLOCK_SYS_GetFreq(FlexCAN0_CLK, &clock_hz) != STATUS_SUCCESS)
    {
        return false;
    }

    /* 16 TQ：SYNC=1、PROP=7、PSEG1=6、PSEG2=2，采样点 87.5%。
     * SDK 位时序字段均为实际值减一。使用 IPC 外设时钟，不依赖 FXOSC。
     */
    const uint32_t denominator = config->bitrate_hz * 16U;
    const uint32_t divider = clock_hz / denominator;

    if ((divider == 0U) || (divider > 256U) || ((clock_hz % denominator) != 0U))
    {
        return false;
    }

    flexcan_user_config_t sdk = {0};
    sdk.max_num_mb = 2U;
    sdk.flexcanMode = FLEXCAN_LOOPBACK_MODE;

    if (config->mode == CAN_MODE_LISTEN_ONLY)
    {
        sdk.flexcanMode = FLEXCAN_LISTEN_ONLY_MODE;
    }
    else if (config->mode == CAN_MODE_NORMAL)
    {
        sdk.flexcanMode = FLEXCAN_NORMAL_MODE;
    }

    sdk.pe_clock = FLEXCAN_CLK_SOURCE_PERIPH;
    sdk.payload = FLEXCAN_PAYLOAD_SIZE_8;
    sdk.fd_enable = false;
    sdk.transfer_type = FLEXCAN_RXFIFO_USING_INTERRUPTS;
    sdk.bitrate.propSeg = 6U;
    sdk.bitrate.phaseSeg1 = 5U;
    sdk.bitrate.phaseSeg2 = 1U;
    sdk.bitrate.preDivider = divider - 1U;
    sdk.bitrate.rJumpwidth = 1U;

    attempted = true;

    if (FLEXCAN_DRV_Init(CAN_INSTANCE, &state, &sdk) != STATUS_SUCCESS)
    {
        return false;
    }

    flexcan_time_segment_t actual = {0};
    FLEXCAN_DRV_GetBitrate(CAN_INSTANCE, &actual);

    if ((actual.propSeg != sdk.bitrate.propSeg) ||
        (actual.phaseSeg1 != sdk.bitrate.phaseSeg1) ||
        (actual.phaseSeg2 != sdk.bitrate.phaseSeg2) ||
        (actual.preDivider != sdk.bitrate.preDivider) ||
        (actual.rJumpwidth != sdk.bitrate.rJumpwidth))
    {
        (void)FLEXCAN_DRV_Deinit(CAN_INSTANCE);
        return false;
    }

    flexcan_data_info_t info = {0};
    info.data_length = 8U;
    info.msg_id_type = config->rx_extended ? FLEXCAN_MSG_ID_EXT : FLEXCAN_MSG_ID_STD;

    FLEXCAN_DRV_SetRxMaskType(CAN_INSTANCE, FLEXCAN_RX_MASK_INDIVIDUAL);

    const uint32_t mask = config->rx_extended ? UINT32_C(0x1FFFFFFF) : UINT32_C(0x7FF);

    if ((FLEXCAN_DRV_SetRxIndividualMask(CAN_INSTANCE, info.msg_id_type, RX_MB, mask) != STATUS_SUCCESS) ||
        (FLEXCAN_DRV_ConfigTxMb(CAN_INSTANCE, TX_MB, &info, config->rx_id) != STATUS_SUCCESS) ||
        (FLEXCAN_DRV_ConfigRxMb(CAN_INSTANCE, RX_MB, &info, config->rx_id) != STATUS_SUCCESS) ||
        (FLEXCAN_DRV_Receive(CAN_INSTANCE, RX_MB, &rx_buffer) != STATUS_SUCCESS))
    {
        (void)FLEXCAN_DRV_Deinit(CAN_INSTANCE);
        return false;
    }

    active_config = *config;
    ready = true;

    return true;
}

Can_Result Can_TrySend(const Can_Frame *frame)
{
    if ((frame == NULL) || (frame->length > 8U) || !ValidId(frame->id, frame->extended))
    {
        return CAN_RESULT_INVALID;
    }

    const Can_Result status = LocalStatus();

    if (status != CAN_RESULT_OK)
    {
        return status;
    }

    if (active_config.mode == CAN_MODE_LISTEN_ONLY)
    {
        return CAN_RESULT_DENIED;
    }

    flexcan_data_info_t info = {0};
    info.msg_id_type = frame->extended ? FLEXCAN_MSG_ID_EXT : FLEXCAN_MSG_ID_STD;
    info.data_length = frame->length;

    /* SDK 同步复制发送数据到硬件邮箱，随后使用中断完成传输。 */
    return MapStatus(FLEXCAN_DRV_Send(CAN_INSTANCE, TX_MB, &info, frame->id, frame->data));
}

Can_Result Can_TryReceive(Can_Frame *frame)
{
    if (frame == NULL)
    {
        return CAN_RESULT_INVALID;
    }

    const Can_Result status = LocalStatus();

    if (status != CAN_RESULT_OK)
    {
        return status;
    }

    const uint32_t irq_state = Interrupt_Lock();
    const status_t transfer = FLEXCAN_DRV_GetTransferStatus(CAN_INSTANCE, RX_MB);

    if (transfer != STATUS_SUCCESS)
    {
        Interrupt_Unlock(irq_state);
        return MapStatus(transfer);
    }

    const flexcan_msgbuff_t received = rx_buffer;
    const status_t rearm = FLEXCAN_DRV_Receive(CAN_INSTANCE, RX_MB, &rx_buffer);
    Interrupt_Unlock(irq_state);

    if (rearm != STATUS_SUCCESS)
    {
        ready = false;
        return CAN_RESULT_ERROR;
    }

    const uint32_t code = (received.cs & CAN_CS_CODE_MASK) >> CAN_CS_CODE_SHIFT;
    const bool extended = (received.cs & CAN_CS_IDE_MASK) != 0U;

    if (code == FLEXCAN_RX_OVERRUN)
    {
        return CAN_RESULT_RX_LOST;
    }

    /* 软件再校验帧类型和 ID，不以硬件掩码代替协议检查。 */
    if ((received.cs & CAN_CS_RTR_MASK) != 0U || (received.dataLen > 8U) ||
        (extended != active_config.rx_extended) || (received.msgId != active_config.rx_id))
    {
        return CAN_RESULT_ERROR;
    }

    Can_Frame valid = {0};
    valid.id = received.msgId;
    valid.extended = extended;
    valid.length = received.dataLen;

    for (uint8_t index = 0U; index < valid.length; ++index)
    {
        valid.data[index] = received.data[index];
    }

    *frame = valid;

    return CAN_RESULT_OK;
}

Can_Result Can_TxStatus(void)
{
    const Can_Result status = LocalStatus();

    return (status == CAN_RESULT_OK) ?
           MapStatus(FLEXCAN_DRV_GetTransferStatus(CAN_INSTANCE, TX_MB)) : status;
}

bool Can_ReadErrorStatus(uint32_t *status)
{
    if (!ready || !Interrupt_CanWait() || (status == NULL))
    {
        return false;
    }

    *status = FLEXCAN_DRV_GetErrorStatus(CAN_INSTANCE);

    return true;
}
