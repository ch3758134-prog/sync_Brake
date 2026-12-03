/**
 * @file adc.h
 * @brief ADC0 外部模拟通道单次转换接口。
 */
#ifndef BSW_DRIVER_ADC_H
#define BSW_DRIVER_ADC_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    ADC_RESULT_OK,
    ADC_RESULT_BUSY,
    ADC_RESULT_INVALID,
    ADC_RESULT_NOT_READY,
    ADC_RESULT_TIMEOUT,
    ADC_RESULT_ERROR
} Adc_Result;

/** @brief 初始化 12 位 ADC0。板级负责模拟引脚、参考电压及信号调理。 */
bool Adc_Init(void);

/**
 * @brief 启动单次外部通道转换，0～16；timeout_ms 为 1～1000。
 * @note 仅主循环调用，Timebase 已启动。转换结果读取前禁止再次启动。
 */
Adc_Result Adc_Start(uint8_t channel, uint32_t timeout_ms);

/**
 * @brief 非阻塞读取单次转换结果，0～4095。
 * @note BUSY 表示尚未完成，非 OK 不更新输出。超时或硬件错误复位 ADC，
 *       调用方确认故障已排除后重新初始化。不转换为电压、电流等业务量。
 */
Adc_Result Adc_Read(uint16_t *raw);

#endif /* BSW_DRIVER_ADC_H */
