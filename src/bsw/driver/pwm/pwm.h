/**
 * @file pwm.h
 * @brief eTMR 单路独立 PWM，当前仅限隔离功率验证。
 */
#ifndef BSW_DRIVER_PWM_H
#define BSW_DRIVER_PWM_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint8_t instance;
    uint8_t channel;
    uint8_t prescaler;     /* 实际分频 1～128。 */
    uint32_t frequency_hz;
} Pwm_Config;

/**
 * @brief 初始化单路高有效 PWM，输出屏蔽请求为低，计数器停止。
 * @note 独占整个 eTMR 实例；不配置引脚，不允许连接制动功率。
 *       仅主循环调用；失败后需复位。实际低电平须测量。
 */
bool Pwm_Init(const Pwm_Config *config);

/** @brief 启动计数器，保持输出屏蔽；不自动恢复上次占空比。 */
bool Pwm_Start(uint8_t instance);

/**
 * @brief 更新占空比，0～999 千分比；0 请求屏蔽为低。
 * @note 不支持 100% 或不足一个计数的脉宽。非零同步更新，
 *       返回 true 表示请求成功，不代表已生效或实际负载状态。
 */
bool Pwm_SetDuty(uint8_t instance, uint16_t duty_permille);

/** @brief 请求输出屏蔽为低并停止计数；不是独立硬件安全关断。 */
bool Pwm_Stop(uint8_t instance);

#endif /* BSW_DRIVER_PWM_H */
