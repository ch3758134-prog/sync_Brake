/**
 * @file interrupt.h
 * @brief MCU 中断控制及临界区接口。
 */
#ifndef BSW_DRIVER_INTERRUPT_H
#define BSW_DRIVER_INTERRUPT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    INTERRUPT_GPIO,
    INTERRUPT_PTMR
} Interrupt_Channel;

/**
 * @brief 禁用 IRQ、清除挂起状态并配置优先级。
 * @param[in] channel 中断逻辑通道。
 * @param[in] priority NVIC 优先级，数值越小优先级越高。
 * @return true 表示配置并回读成功；false 表示配置无效。
 * @note 初始化上下文使用；本接口不使能 IRQ。
 */
bool Interrupt_Configure(Interrupt_Channel channel, uint8_t priority);

/** @brief 使能指定 IRQ；无效通道不执行操作。 */
void Interrupt_Enable(Interrupt_Channel channel);

/** @brief 禁用指定 IRQ；无效通道不执行操作。 */
void Interrupt_Disable(Interrupt_Channel channel);

/**
 * @brief 保存 PRIMASK 并屏蔽可屏蔽中断。
 * @return 进入临界区前的 PRIMASK 值。
 * @note 必须与 Interrupt_Unlock 成对、按嵌套顺序使用；临界区应尽量短。
 */
uint32_t Interrupt_Lock(void);

/** @brief 恢复 Interrupt_Lock 返回的原始 PRIMASK 状态。 */
void Interrupt_Unlock(uint32_t state);

/** @brief 判断当前是否处于允许阻塞等待的主循环上下文。 */
bool Interrupt_CanWait(void);

#endif /* BSW_DRIVER_INTERRUPT_H */
