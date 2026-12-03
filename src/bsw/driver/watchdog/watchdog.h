/**
 * @file watchdog.h
 * @brief 硬件看门狗驱动接口，独立于业务运行监督策略。
 */
#ifndef BSW_DRIVER_WATCHDOG_H
#define BSW_DRIVER_WATCHDOG_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint32_t timeout_ticks;    /* WDG 时钟计数值，非毫秒；必须非零。 */
    bool run_in_debug;
    bool run_in_deepsleep;
} Watchdog_Config;

/**
 * @brief 显式启动 WDG0，普通模式，超时直接复位，配置锁定至复位。
 * @note Clock_Init 后、允许中断的主循环上下文调用，仅可启动一次。
 *       SDK 选择 SIRC；实际计数频率及超时需独立实测。
 *       初始化可能触发复位，失败时不得假定看门狗未启动。
 *       本接口不负责决定何时允许喂狗，也不提供运行期关闭接口。
 */
bool Watchdog_Init(const Watchdog_Config *config);

/**
 * @brief 执行一次硬件喂狗；仅主循环中的运行监督调用方使用。
 * @return true 表示已提交刷新序列，不证明计数已刷新或业务健康。
 */
bool Watchdog_Feed(void);

/** @brief 读取当前硬件计数值；未成功初始化或指针无效则返回 false。 */
bool Watchdog_ReadCounter(uint32_t *ticks);

#endif /* BSW_DRIVER_WATCHDOG_H */
