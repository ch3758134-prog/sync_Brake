/**
 * @file adc.c
 * @brief ADC0 软件触发单通道采样，复用 SDK 配置和 FIFO 访问。
 */

#include "adc.h"

#include <stddef.h>

#include "adc_driver.h"
#include "adc_hw_access.h"
#include "bs_clock.h"
#include "interrupt.h"
#include "timebase.h"

#define ADC_READY_POLL_LIMIT (100000U)
#define ADC_MAX_TIMEOUT_MS   (1000U)
#define ADC_MAX_RAW          (4095U)

static bool ready;
static bool pending;
static uint8_t active_channel;
static uint32_t start_ms;
static uint32_t limit_ms;

static Adc_Result ResetAfterError(Adc_Result result)
{
    ADC_DRV_Reset(0U);
    ready = false;
    pending = false;

    return result;
}

bool Adc_Init(void)
{
    if (ready || !Interrupt_CanWait() || !Clock_EnablePeripheral(CLOCK_PERIPHERAL_ADC0))
    {
        return false;
    }

    ADC_DRV_Reset(0U);

    adc_converter_config_t config = {0};
    ADC_DRV_InitConverterStruct(&config);
    config.sequenceConfig.sequenceMode = ADC_CONV_LOOP;
    config.sequenceConfig.totalChannels = 1U;
    config.sequenceConfig.channels[0] = ADC_INPUTCHAN_EXT0;

    /* FIRC/4 再经 SDK 默认 ADC 分频 /3，标称转换时钟 4 MHz。 */
    if (ADC_DRV_ConfigConverter(0U, &config) != STATUS_SUCCESS)
    {
        return false;
    }

    ADC_DRV_Enable(0U);

    for (uint32_t poll = 0U; poll < ADC_READY_POLL_LIMIT; ++poll)
    {
        if (ADC_DRV_GetReadyFlag(0U))
        {
            ready = true;
            return true;
        }
    }

    (void)ResetAfterError(ADC_RESULT_TIMEOUT);

    return false;
}

Adc_Result Adc_Start(uint8_t channel, uint32_t timeout_ms)
{
    if ((channel >= FEATURE_ADC_MAX_NUM_EXT_CHANS) ||
        (timeout_ms == 0U) || (timeout_ms > ADC_MAX_TIMEOUT_MS))
    {
        return ADC_RESULT_INVALID;
    }

    if (!ready || !Timebase_IsReady() || !Interrupt_CanWait())
    {
        return ADC_RESULT_NOT_READY;
    }

    if (pending)
    {
        return ADC_RESULT_BUSY;
    }

    /* 仅在转换空闲时改序列，避免 SDK 内部停止转换的无限等待。 */
    if (ADC_GetConvActiveFlag(ADC0) || ((ADC0->STS & ADC_STS_EMPTY_MASK) == 0U))
    {
        return ResetAfterError(ADC_RESULT_ERROR);
    }

    adc_sequence_config_t sequence = {0};
    ADC_DRV_InitSequenceStruct(&sequence);
    sequence.totalChannels = 1U;
    sequence.channels[0] = (adc_inputchannel_t)channel;
    sequence.sequenceMode = ADC_CONV_LOOP;
    ADC_DRV_ConfigSequence(0U, &sequence);

    ADC_DRV_ClearEocFlagCmd(0U);
    ADC_DRV_ClearEoseqFlagCmd(0U);
    ADC_DRV_ClearOvrFlagCmd(0U);

    if (ADC_DRV_GetEndOfSequenceFlag(0U) || ADC_DRV_GetOvrRunOfConversionFlag(0U))
    {
        return ResetAfterError(ADC_RESULT_ERROR);
    }

    active_channel = channel;
    start_ms = Timebase_NowMs();
    limit_ms = timeout_ms;
    pending = true;

    /* 已使能 ADC，仅发起转换，不重复执行 SDK Enable 流程。 */
    ADC_Start(ADC0);

    return ADC_RESULT_OK;
}

Adc_Result Adc_Read(uint16_t *raw)
{
    if (raw == NULL)
    {
        return ADC_RESULT_INVALID;
    }

    if (!ready || !pending || !Timebase_IsReady() || !Interrupt_CanWait())
    {
        return ADC_RESULT_NOT_READY;
    }

    if (ADC_DRV_GetOvrRunOfConversionFlag(0U))
    {
        return ResetAfterError(ADC_RESULT_ERROR);
    }

    if (ADC_DRV_GetEndOfSequenceFlag(0U) && !ADC_GetConvActiveFlag(ADC0))
    {
        if ((ADC0->STS & ADC_STS_EMPTY_MASK) != 0U)
        {
            return ResetAfterError(ADC_RESULT_ERROR);
        }

        const uint32_t entry = ADC_DRV_ReadSeqtagAndData(0U);
        const uint32_t channel = (entry & ADC_FIFO_CHID_MASK) >> ADC_FIFO_CHID_SHIFT;
        const uint32_t value = entry & ADC_FIFO_DATA_MASK;

        if ((channel != active_channel) || (value > ADC_MAX_RAW) ||
            ((ADC0->STS & ADC_STS_EMPTY_MASK) == 0U))
        {
            return ResetAfterError(ADC_RESULT_ERROR);
        }

        pending = false;
        *raw = (uint16_t)value;

        return ADC_RESULT_OK;
    }

    if (Timebase_Elapsed(start_ms, limit_ms))
    {
        return ResetAfterError(ADC_RESULT_TIMEOUT);
    }

    return ADC_RESULT_BUSY;
}
