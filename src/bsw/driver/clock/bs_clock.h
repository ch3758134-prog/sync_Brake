/**
 * @file bs_clock.h
 * @brief MCU 时钟配置与频率查询接口。
 */
#ifndef BSW_DRIVER_CLOCK_H
#define BSW_DRIVER_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

/* 固定 FIRC 时钟方案。分频值为实际倍数，不是寄存器编码。 */
typedef struct
{
    uint8_t core_div;      /* 内核时钟分频 */
    uint8_t fast_div;      /* 快速总线分频 */
    uint8_t slow_div;      /* 慢速总线分频 */
    uint8_t flash_wait;    /* Flash 等待周期配置值 */
} Clock_Config;

typedef struct
{
    uint32_t core_hz;
    uint32_t fast_hz;
    uint32_t slow_hz;
} Clock_Frequencies;

/* 当前已实现的外设时钟资源。 */
typedef enum
{
    CLOCK_PERIPHERAL_GPIO,
    CLOCK_PERIPHERAL_PTMR,
    CLOCK_PERIPHERAL_UART0,
    CLOCK_PERIPHERAL_UART1,
    CLOCK_PERIPHERAL_UART2,
    CLOCK_PERIPHERAL_I2C0,
    CLOCK_PERIPHERAL_I2C1,
    CLOCK_PERIPHERAL_WDG0,
    CLOCK_PERIPHERAL_ADC0,
    CLOCK_PERIPHERAL_ETMR0,
    CLOCK_PERIPHERAL_ETMR1,
    CLOCK_PERIPHERAL_ETMR2,
    CLOCK_PERIPHERAL_EFM,
    CLOCK_PERIPHERAL_CAN0,
    CLOCK_PERIPHERAL_SPI2,
    CLOCK_PERIPHERAL_COUNT
} Clock_Peripheral;

/**
 * @brief 按固定 FIRC 方案初始化时钟树，并校验配置结果。
 * @param[in] config 时钟配置，不能为空。
 * @return true 表示成功；false 表示配置不合法、重复初始化或硬件校验失败。
 * @note 仅在启动阶段调用；失败后不得继续初始化依赖时钟的外设。
 */
bool Clock_Init(const Clock_Config *config);

/**
 * @brief 读取 SDK 根据寄存器配置推算的内核与总线频率，单位 Hz。
 * @param[out] out 频率快照，不能为空。
 * @return true 表示三项均有效；失败时快照可能只包含部分结果。
 * @note 不是仪器实测频率。
 */
bool Clock_Read(Clock_Frequencies *out);

/**
 * @brief 首次使能指定外设时钟，后续重复调用不重新配置已成功的时钟。
 * @param[in] peripheral 外设时钟资源。
 * @return true 表示门控/时钟配置检查通过；false 表示参数或时钟状态异常。
 * @note 仅在 Clock_Init 成功后的初始化上下文调用；不代表外设已实际运行。
 */
bool Clock_EnablePeripheral(Clock_Peripheral peripheral);

#endif /* BSW_DRIVER_CLOCK_H */
