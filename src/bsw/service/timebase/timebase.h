/**
 * @file timebase.h
 * @brief 基于独占 pTMR 通道的统一毫秒时间服务。
 */
#ifndef BSW_SERVICE_TIMEBASE_H
#define BSW_SERVICE_TIMEBASE_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief 初始化并启动 1 ms 周期时间基准。
 * @param[in] timer_channel 由 Board 分配的独占定时器通道。
 * @return true 表示已启动；false 表示失败或重复初始化。
 * @note Timer_Init 成功后、主循环上下文调用。
 */
bool Timebase_Init(uint8_t timer_channel);

/** @brief 返回时间基准是否完成启动配置；不表示计数仍在前进。 */
bool Timebase_IsReady(void);

/**
 * @brief 获取当前毫秒计数，允许 uint32_t 自然回绕。
 * @return 启动后累计 tick 数；未初始化时不能作为有效时间使用。
 * @note 对齐 32 位计数由 ISR 单独写入；主循环和 ISR 可读取。
 */
uint32_t Timebase_NowMs(void);

/**
 * @brief 判断从起始时间到当前是否已达到指定间隔。
 * @param[in] start_ms 起始计数，毫秒。
 * @param[in] duration_ms 间隔，毫秒。
 * @return true 表示已达到；未就绪或未达到时返回 false。
 * @note 采用无符号差值，调用方必须在一次完整计数回绕内完成判断。
 */
bool Timebase_Elapsed(uint32_t start_ms, uint32_t duration_ms);

#endif /* BSW_SERVICE_TIMEBASE_H */
