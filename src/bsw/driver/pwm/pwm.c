/**
 * @file pwm.c
 * @brief 基于 SDK eTMR 的单路高有效 PWM、同步更新及停止。
 */

#include "pwm.h"

#include <stddef.h>

#include "bs_clock.h"
#include "etmr/etmr_common.h"
#include "etmr/etmr_pwm_driver.h"
#include "interrupt.h"

static const uint8_t channel_counts[] = FEATURE_eTMR_CHANNEL_COUNTS;
static etmr_state_t states[eTMR_INSTANCE_COUNT];
static bool attempted[eTMR_INSTANCE_COUNT];
static bool ready[eTMR_INSTANCE_COUNT];
static bool running[eTMR_INSTANCE_COUNT];
static uint8_t channels[eTMR_INSTANCE_COUNT];
static uint32_t periods[eTMR_INSTANCE_COUNT];

static bool IsReady(uint8_t instance)
{
    return (instance < eTMR_INSTANCE_COUNT) && ready[instance] && Interrupt_CanWait();
}

static uint8_t ChannelMask(uint8_t instance)
{
    return (uint8_t)((1U << channel_counts[instance]) - 1U);
}

static bool MaskLow(uint8_t instance)
{
    /* CHMASK 每通道两位输出值，00 为低；仅操作该实例实际存在的通道。 */
    return eTMR_DRV_SetChnOutMask(instance, ChannelMask(instance), 0U, true) == STATUS_SUCCESS;
}

bool Pwm_Init(const Pwm_Config *config)
{
    if ((config == NULL) || (config->instance >= eTMR_INSTANCE_COUNT) ||
        (config->prescaler == 0U) || (config->prescaler > 128U) ||
        (config->frequency_hz == 0U) || !Interrupt_CanWait())
    {
        return false;
    }

    const uint8_t instance = config->instance;

    if (attempted[instance] || (config->channel >= channel_counts[instance]))
    {
        return false;
    }

    const Clock_Peripheral clock = (Clock_Peripheral)(CLOCK_PERIPHERAL_ETMR0 + instance);

    if (!Clock_EnablePeripheral(clock))
    {
        return false;
    }

    Clock_Frequencies clocks;

    if (!Clock_Read(&clocks))
    {
        return false;
    }

    if ((clocks.fast_hz % config->prescaler) != 0U)
    {
        return false;
    }

    const uint32_t timer_hz = clocks.fast_hz / config->prescaler;
    const uint32_t period = timer_hz / config->frequency_hz;

    /* 16 位 MOD；要求整除，避免默默改变目标频率。 */
    if ((period < 2U) || (period > UINT16_MAX) || ((timer_hz % config->frequency_hz) != 0U))
    {
        return false;
    }

    attempted[instance] = true;
    etmr_pwm_sync_t sync = {0};
    etmr_user_config_t user = {0};
    user.syncMethod = &sync;
    eTMR_DRV_GetDefaultConfig(&user);
    user.etmrPrescaler = config->prescaler;
    user.debugMode = false;

    if (eTMR_DRV_Init(instance, &user, &states[instance]) != STATUS_SUCCESS)
    {
        return false;
    }

    eTMR_DRV_Disable(instance);

    if ((eTMR_DRV_GetFrequency(instance) != timer_hz) || !MaskLow(instance))
    {
        return false;
    }

    etmr_pwm_ch_param_t channel = {0};
    channel.hwChannelId = config->channel;
    channel.polarity = eTMR_POLARITY_NORMAL;
    channel.align = eTMR_PWM_RIGHT_EDGE_ALIGN;
    channel.typeOfUpdate = eTMR_PWM_UPDATE_IN_TICKS;

    etmr_pwm_param_t pwm = {0};
    pwm.nNumPwmChannels = 1U;
    pwm.mode = eTMR_PWM_MODE;
    pwm.uFrequencyHZ = config->frequency_hz;
    pwm.pwmChannelConfig = &channel;

    if ((eTMR_DRV_InitPwm(instance, &pwm) != STATUS_SUCCESS) ||
        !MaskLow(instance) || (eTMR_DRV_SetLdok(instance) != STATUS_SUCCESS))
    {
        eTMR_DRV_Disable(instance);
        return false;
    }

    channels[instance] = config->channel;
    periods[instance] = period;
    ready[instance] = true;

    return true;
}

bool Pwm_Start(uint8_t instance)
{
    if (!IsReady(instance) || running[instance] || !MaskLow(instance) ||
        (eTMR_DRV_SetLdok(instance) != STATUS_SUCCESS))
    {
        return false;
    }

    eTMR_DRV_Enable(instance);
    running[instance] = true;

    return true;
}

bool Pwm_SetDuty(uint8_t instance, uint16_t duty_permille)
{
    if (!IsReady(instance) || !running[instance] || (duty_permille >= 1000U))
    {
        return false;
    }

    if (duty_permille == 0U)
    {
        return MaskLow(instance);
    }

    const uint32_t ticks = (periods[instance] * duty_permille) / 1000U;

    if ((ticks == 0U) || (ticks >= periods[instance]))
    {
        return false;
    }

    /* SDK 的右对齐 ticks 计算为 period - ticks - 1，避免 100% 边界。 */
    if ((eTMR_DRV_ClearLdok(instance) != STATUS_SUCCESS) ||
        (eTMR_DRV_UpdatePwmChannel(instance, channels[instance], ticks, 0U) != STATUS_SUCCESS))
    {
        (void)MaskLow(instance);
        return false;
    }

    const uint8_t mask = (uint8_t)(ChannelMask(instance) & ~(1U << channels[instance]));

    /* 通道屏蔽与比较值随寄存器加载同步，其他通道始终请求低。 */
    if (eTMR_DRV_SetChnOutMask(instance, mask, 0U, false) != STATUS_SUCCESS)
    {
        (void)MaskLow(instance);
        return false;
    }

    return true;
}

bool Pwm_Stop(uint8_t instance)
{
    if (!IsReady(instance))
    {
        return false;
    }

    const bool masked = MaskLow(instance);
    eTMR_DRV_Disable(instance);
    running[instance] = false;

    return masked;
}
