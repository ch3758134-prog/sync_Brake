/**
 * @file bma510.h
 * @brief BMA510 三轴加速度计设备接口，当前使用 I2C。
 */
#ifndef BSW_DEVICE_BMA510_H
#define BSW_DEVICE_BMA510_H

#include <stdint.h>

#include "i2c.h"

typedef enum
{
    BMA510_RESULT_OK,
    BMA510_RESULT_NO_DATA,
    BMA510_RESULT_INVALID_ARGUMENT,
    BMA510_RESULT_NOT_READY,
    BMA510_RESULT_BUS_ERROR,
    BMA510_RESULT_WRONG_ID,
    BMA510_RESULT_HEALTH_ERROR,
    BMA510_RESULT_CONFIG_ERROR,
    BMA510_RESULT_INVALID_DATA,
    BMA510_RESULT_TIMEOUT
} Bma510_Result;

typedef enum
{
    BMA510_STAGE_NONE,
    BMA510_STAGE_STARTUP,
    BMA510_STAGE_SELECT,
    BMA510_STAGE_RESET,
    BMA510_STAGE_RESELECT,
    BMA510_STAGE_HEALTH,
    BMA510_STAGE_INT2,
    BMA510_STAGE_CONFIG,
    BMA510_STAGE_FIRST_SAMPLE,
    BMA510_STAGE_READY,
    BMA510_STAGE_SAMPLE
} Bma510_Stage;

typedef struct
{
    Bma510_Stage stage;
    uint8_t reg;
    bool write;
    I2c_Phase phase;
} Bma510_Diagnostic;

typedef struct
{
    const I2c_Config *bus_config;  /* 已初始化的板级 I2C 配置，仅初始化时使用。 */
    uint16_t odr_hz;               /* 50、100 或 200 Hz，HPM。 */
    uint8_t range_g;               /* 2、4、8 或 16 g。 */
    bool power_on_only;            /* 台架冷启动对照；true 要求传感器已实际断电重启。 */
} Bma510_Config;

typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;
    uint8_t range_g;
    uint32_t read_ms;             /* MCU 读取完成时间，不是传感器采样时间。 */
} Bma510_Sample;

/**
 * @brief 识别设备，按配置选择复位策略，完成健康检查、配置及首样本检查。
 * @note power_on_only 仅用于已确认 POR 的台架对照，不适用于 MCU 单独复位。
 * @note 单传感器、单主循环调用方。外部供电须稳定，Timebase 和 I2C 已初始化。
 *       初始化期间独占该总线；预期 NACK 后允许按原板级配置重新初始化 I2C。
 *       失败不发布就绪状态；调用方排除故障并恢复 I2C 后可重新初始化。
 */
Bma510_Result Bma510_Init(const Bma510_Config *config);

/**
 * @brief 查询状态并读取最新三轴原始值。
 * @note 不等待新样本到达；I2C 事务本身有等待期限。
 *       非 OK 不修改输出；不保证每个样本均被读取或不重复。
 *       总线、配置或健康错误使设备失去就绪状态。
 */
Bma510_Result Bma510_ReadRaw(Bma510_Sample *sample);

/** @brief 检查芯片身份、健康状态及当前采样配置；失败后需重新初始化。 */
Bma510_Result Bma510_CheckHealth(void);

/** @brief 返回最近一次 I2C 事务结果，供调用方区分通信故障。 */
I2c_Result Bma510_LastBusResult(void);

/** @brief 最近寄存器访问及所在阶段，失败后保留；不发起总线事务。 */
Bma510_Diagnostic Bma510_GetDiagnostic(void);

#endif /* BSW_DEVICE_BMA510_H */
