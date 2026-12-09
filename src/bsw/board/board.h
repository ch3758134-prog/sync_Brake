/**
 * @file board.h
 * @brief 评估板资源初始化及板级输入访问接口。
 */
#ifndef BSW_BOARD_H
#define BSW_BOARD_H

#include <stdbool.h>
#include <stdint.h>

/* 初始化按依赖顺序进行，返回首个失败阶段。 */
typedef enum
{
    BOARD_INIT_OK,
    BOARD_INIT_CLOCK_ERROR,
    BOARD_INIT_GPIO_ERROR,
    BOARD_INIT_TIMER_ERROR,
    BOARD_INIT_IRQ_ERROR
} Board_InitResult;

/**
 * @brief 依次初始化时钟、GPIO、定时器、时间基准及按键 IRQ。
 * @return 初始化阶段结果；非 BOARD_INIT_OK 时不得进入正常运行。
 * @note 启动阶段调用一次，失败不执行重试或完整硬件回滚。
 */
Board_InitResult Board_Init(void);

/** @brief 返回 SW1 已消费的 IRQ 事件计数，允许自然回绕，不等于有效按键次数。 */
uint32_t Board_Key1EdgeCount(void);

/**
 * @brief 读取 SW1 逻辑状态（已转换低有效电平）。
 * @param[out] pressed true 表示按下；失败时不更新。
 * @return true 表示读取成功；false 表示参数或通道无效。
 */
bool Board_ReadKey1(bool *pressed);

/**
 * @brief 读取 SW2 逻辑状态（已转换低有效电平）。
 * @param[out] pressed true 表示按下；失败时不更新。
 * @return true 表示读取成功；false 表示参数或通道无效。
 */
bool Board_ReadKey2(bool *pressed);

/** @brief EVB LCD 专用 SPI2 初始化，仅硬件 SPI 构建链接。 */
bool Board_LcdSpiInit(void);

/** @brief 同步发送 1～132 字节；超时/异常后锁存故障，须复位恢复。 */
bool Board_LcdSpiWrite(const uint8_t *data, uint16_t length);

#endif /* BSW_BOARD_H */
