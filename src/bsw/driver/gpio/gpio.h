/**
 * @file gpio.h
 * @brief GPIO 逻辑通道驱动接口，不向调用者暴露厂商寄存器或 SDK 类型。
 */
#ifndef BSW_DRIVER_GPIO_H
#define BSW_DRIVER_GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    GPIO_PORT_A,
    GPIO_PORT_B,
    GPIO_PORT_C,
    GPIO_PORT_D,
    GPIO_PORT_E
} Gpio_Port;

typedef enum
{
    GPIO_INPUT,
    GPIO_OUTPUT
} Gpio_Direction;

typedef enum
{
    GPIO_PULL_NONE,
    GPIO_PULL_UP,
    GPIO_PULL_DOWN
} Gpio_Pull;

typedef enum
{
    GPIO_EDGE_DISABLED,
    GPIO_EDGE_RISING,
    GPIO_EDGE_FALLING,
    GPIO_EDGE_BOTH
} Gpio_Edge;

/* 物理引脚配置；由 Board 持有，不在运行中改变。 */
typedef struct
{
    Gpio_Port port;
    uint8_t pin;               /* 端口内引脚编号 */
    Gpio_Direction direction;
    Gpio_Pull pull;
    bool initial_high;         /* 输出初始物理电平，输入通道忽略 */
} Gpio_Config;

/**
 * @brief 校验配置表并初始化全部 GPIO 通道。
 * @param[in] config 配置表，须在初始化后持续有效且不可修改。
 * @param[in] count 配置表项数，非零；通道编号为表索引。
 * @return true 表示全部配置及回读通过；false 表示失败。
 * @note 仅启动阶段调用。失败可能已部分配置硬件，不得继续运行或假定自动回滚。
 */
bool Gpio_Init(const Gpio_Config *config, uint8_t count);

/**
 * @brief 读取指定输入通道的实际输入电平。
 * @param[in] channel 逻辑通道编号。
 * @param[out] high true 表示高电平，失败时不更新。
 * @return true 表示读取成功；false 表示通道、方向或指针无效。
 * @note 不用于读取输出锁存值或确认外部负载实际状态。
 */
bool Gpio_Read(uint8_t channel, bool *high);

/**
 * @brief 设置输出通道的物理电平，true 为高电平。
 * @param[in] channel 逻辑通道编号。
 * @param[in] high 目标电平。
 * @return true 表示已写入；false 表示通道或方向无效。
 * @note 不代表外部电路已执行；有效电平由板级或设备模块解释。
 */
bool Gpio_Write(uint8_t channel, bool high);

/**
 * @brief 根据输出锁存值翻转指定输出，临界区内完成读改操作。
 * @param[in] channel 输出通道编号。
 * @return true 表示已翻转；false 表示通道或方向无效。
 */
bool Gpio_Toggle(uint8_t channel);

/**
 * @brief 设置输入通道边沿触发方式并清除旧事件。
 * @param[in] channel 输入通道编号。
 * @param[in] edge 边沿模式。
 * @return true 表示配置成功；false 表示参数或方向无效。
 * @note 共享 IRQ 的 NVIC 配置由 Interrupt/Board 负责。
 */
bool Gpio_ConfigureEdge(uint8_t channel, Gpio_Edge edge);

/**
 * @brief 查询并清除指定输入的挂起事件。
 * @param[in] channel 输入通道编号。
 * @return true 表示有事件且已清除；false 表示无事件或通道无效。
 * @note 由共享 GPIO ISR 的唯一事件消费者调用，不是完整边沿计数器。
 */
bool Gpio_TakeEdge(uint8_t channel);

#endif /* BSW_DRIVER_GPIO_H */
