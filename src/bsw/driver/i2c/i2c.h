/**
 * @file i2c.h
 * @brief I2C 主机字节传输接口，不暴露厂商 SDK 类型。
 */
#ifndef BSW_DRIVER_I2C_H
#define BSW_DRIVER_I2C_H

#include <stdbool.h>
#include <stdint.h>

#include "gpio.h"

typedef enum
{
    I2C_RESULT_OK,
    I2C_RESULT_INVALID,
    I2C_RESULT_NOT_READY,
    I2C_RESULT_BUSY,
    I2C_RESULT_NACK,
    I2C_RESULT_TIMEOUT,
    I2C_RESULT_ARBITRATION_LOST,
    I2C_RESULT_ERROR
} I2c_Result;

/* 最近一次已接纳事务的阶段；失败后保留，供诊断使用。 */
typedef enum
{
    I2C_PHASE_NONE,
    I2C_PHASE_BUS_IDLE,
    I2C_PHASE_WRITE,
    I2C_PHASE_READ,
    I2C_PHASE_COMPLETE
} I2c_Phase;

typedef struct
{
    Gpio_Port port;
    uint8_t pin;
    uint8_t mux;
} I2c_Pin;

/* 板级配置保证复用映射正确、总线具有外部上拉且引脚不被其他模块占用。 */
typedef struct
{
    uint8_t instance;
    I2c_Pin scl;
    I2c_Pin sda;
    uint32_t baud_rate_hz;    /* 当前支持 100 kHz 或 400 kHz。 */
    uint8_t irq_priority;
    bool software_mode;       /* GPIO 开漏模拟；仅用于台架对照。 */
} I2c_Config;

/**
 * @brief 初始化 I2C 主机，选择 SDK 中断或 GPIO 模拟传输，不启用 DMA。
 * @note Clock_Init 后、主循环上下文调用。失败可能已配置引脚。
 *       传输失败后须确认总线已恢复，再显式重新初始化。
 * @return true 表示配置检查通过，不代表从机在线。
 */
bool I2c_Init(const I2c_Config *config);

/**
 * @brief 启动前检查总线，SDA 被拉低时最多发送9个恢复时钟，成功后释放两线。
 * @note 仅限独占单主机、尚未初始化的实例及已就绪时基；不适用于正在写 EEPROM 的总线。
 *       GPIO 开漏模拟，不主动推高；SCL持续低或恢复失败立即拒绝启动。
 *       pulses 返回已尝试恢复的时钟数，不含 STOP；返回后须显式 I2c_Init。
 */
I2c_Result I2c_RecoverBus(const I2c_Config *config, uint8_t *pulses);

/**
 * @brief 完成一次 7 位地址传输，支持写、读以及写后重复 START 读。
 * @param[in] instance I2C 实例编号。
 * @param[in] address 7 位地址 0x08～0x77，不左移。
 * @param[in] tx 写缓冲，tx_size=0 时可为空。
 * @param[in] tx_size 写字节数，0～256。
 * @param[out] rx 读缓冲，rx_size=0 时可为空。
 * @param[in] rx_size 读字节数，0～256；至少一个方向非零。
 * @param[in] timeout_ms 整次事务等待期限，1～1000 ms。
 * @note 单一主循环调用方，Timebase 已启动且中断可响应。
 *       成功等待 STOP；失败时读缓冲可能部分改变，不得使用。
 *       已启动的事务失败时关闭该实例并清理 SDK 缓冲引用；
 *       不保证外部从机释放总线。须重新初始化才可继续使用。
 */
I2c_Result I2c_Transfer(uint8_t instance, uint8_t address,
                        const uint8_t *tx, uint16_t tx_size,
                        uint8_t *rx, uint16_t rx_size,
                        uint32_t timeout_ms);

/* 初始化回读：电平位0=SCL、位1=SDA；0xFF表示未测。
 * stage: 1 参数、2 时钟、3 SCL配置、4 SDA配置、5 GPIO空闲、6 就绪、
 * 7 SDK主机初始化、8 速率/IRQ检查。硬件模式的电平为 ALT 复用下 GPIO 读值。
 * SDK返回值、MSTS、速率未测为 UINT32_MAX，IRQ未测为0xFF。
 */
typedef struct
{
    uint8_t stage;
    uint8_t initial_levels;
    uint8_t settled_levels;
    uint8_t weak_pull_levels;
    uint8_t restored_levels;
    uint8_t scl_mux;
    uint8_t sda_mux;
    uint8_t input_enabled;
    uint8_t output_enabled;
    uint8_t output_latch;
    uint8_t actual_irq_priority;
    uint32_t sdk_status;
    uint32_t master_status;
    uint32_t actual_baud_hz;
} I2c_InitDiagnostic;

/** @brief 最近一次主机初始化回读，不访问总线。 */
I2c_InitDiagnostic I2c_LastInitDiagnostic(void);

/** @brief 查询最近一次已接纳事务阶段；不访问硬件，释放实例后仍可查询。 */
I2c_Phase I2c_LastPhase(uint8_t instance);

/** @brief 主循环上下文释放已初始化的实例；不改变板级引脚分配。 */
bool I2c_Deinit(uint8_t instance);

#endif /* BSW_DRIVER_I2C_H */
