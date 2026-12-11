/**
 * @file timer.h
 * @brief pTMR0 周期定时驱动接口，时间单位为微秒。
 */
#ifndef BSW_DRIVER_TIMER_H
#define BSW_DRIVER_TIMER_H

#include <stdbool.h>
#include <stdint.h>

/* 在共享定时器 ISR 中调用；不得阻塞或执行长时间操作。 */
typedef void (*Timer_Callback)(void);

/**
 * @brief 初始化 pTMR0 及共享 IRQ，清除全部四个通道的旧状态。
 * @param[in] priority NVIC 中断优先级。
 * @return true 表示初始化成功；false 表示失败或重复初始化。
 * @note 仅在系统时钟初始化后的启动阶段调用。
 */
bool Timer_Init(uint8_t priority);

/**
 * @brief 配置已停止通道的周期与回调函数，不立即启动。
 * @param[in] channel pTMR0 通道编号，0～3。
 * @param[in] period_us 周期，微秒，非零且须可转换为整数时钟计数。
 * @param[in] callback 非空 ISR 回调。
 * @return true 表示配置及重载值回读成功；false 表示失败。
 * @note 主循环调用； Timebase 占用的通道不得由其他模块重新配置。
 */
bool Timer_Configure(uint8_t channel, uint32_t period_us, Timer_Callback callback);

/** @brief 启动已配置的停止通道；true 表示已启动，false 表示状态或参数无效。 */
bool Timer_Start(uint8_t channel);

/** @brief 启动独占32位自由倒计数通道，不使能通道IRQ；与周期回调互斥。 */
bool Timer_StartCounter(uint8_t channel);

/** @brief 读取自由倒计数值；两次读取间隔须小于完整回绕周期。 */
bool Timer_ReadCounter(uint8_t channel, uint32_t *count);

/** @brief 停止运行中的通道并清除事件；true 表示成功，false 表示状态或参数无效。 */
bool Timer_Stop(uint8_t channel);

#endif /* BSW_DRIVER_TIMER_H */
