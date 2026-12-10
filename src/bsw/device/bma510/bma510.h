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
    BMA510_STAGE_SAMPLE,
    BMA510_STAGE_RESET_PREPARE,
    BMA510_STAGE_RESET_VERIFY
} Bma510_Stage;

typedef struct
{
    Bma510_Stage stage;
    uint8_t reg;
    bool write;
    I2c_Phase phase;
    I2c_Result reset_bus_result;
} Bma510_Diagnostic;

typedef struct
{
    const I2c_Config *bus_config;  /* 运行期板级 I2C 配置，仅初始化时使用。 */
    uint16_t odr_hz;               /* 50、100 或 200 Hz，HPM。 */
    uint8_t range_g;               /* 2、4、8 或 16 g。 */
    bool reset_via_gpio;           /* 仅启动识别及软复位使用 GPIO，之后恢复运行期配置。 */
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
 * @brief 初始化总线、识别及软复位设备，验证复位、健康、配置及首样本。
 * @note 单传感器、单主循环调用方。供电须稳定、Timebase 已启动、I2C 尚未初始化，
 *       调用方已确认总线空闲或完成总线清除；初始化期间独占总线。
 *       reset_via_gpio 仅改变启动事务传输方式，不改变运行期配置。
 *       失败不发布就绪状态；排障后显式释放/恢复总线方可重新初始化。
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
