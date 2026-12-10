/**
 * @file bma510.c
 * @brief BST-BMA510-DS000-03 Rev.1.0 的 I2C 初始化及原始采样实现。
 */

#include "bma510.h"

#include <stdbool.h>
#include <stddef.h>

#include "interrupt.h"
#include "timebase.h"

/* 数据手册 §3、§4.2、§5.2.3、§6.1.2。地址为未左移的 7 位值。 */
#define BMA510_ADDRESS             (0x18U)
#define BMA510_CHIP_ID             (0xC0U)
#define REG_CHIP_ID                (0x00U)
#define REG_HEALTH_STATUS          (0x02U)
#define REG_CONFIG_STATUS          (0x10U)
#define REG_SENSOR_STATUS          (0x11U)
#define REG_ACC_DATA_0             (0x18U)
#define REG_ACC_CONF_0             (0x30U)
#define REG_ACC_CONF_1             (0x31U)
#define REG_ACC_CONF_2             (0x32U)
#define REG_INT2_CONF              (0x35U)
#define REG_INT_MAP_0              (0x36U)
#define REG_CMD                    (0x7EU)

#define HEALTH_MASK                (0x0FU)
#define HEALTH_OK                  (0x0FU)
#define ACC_CONFIG_ERROR           (0x02U)
#define SENSOR_READY               (0x04U)
#define ACC_DATA_READY             (0x01U)
#define ACC_DISABLE                (0x00U)
#define ACC_ENABLE                 (0x0FU)
#define ACC_HPM_NORMAL_FILTER       (0xA0U)
#define ACC_LOW_NOISE_ROLLOFF_60DB  (0x0CU)
#define INT2_IDLE_HIGH_OUTPUT      (0x01U)
#define CMD_SOFT_RESET             (0xB6U)
#define ACC_INVALID_RAW            (0x8000U)

#define BUS_TIMEOUT_MS             (20U)
#define STARTUP_WAIT_TICKS         (4U)
#define REGISTER_WAIT_TICKS        (2U)
#define FIRST_SAMPLE_TIMEOUT_MS    (100U)
/* 防止 Timebase 停滞导致本模块轮询永久等待；不是硬件独立计时。 */
#define MAX_STAGNANT_POLLS          (1000000U)

static uint8_t bus_instance;
static uint8_t range_g;
static uint8_t acc_conf_1;
static uint8_t acc_conf_2;
static bool ready;
static I2c_Result last_bus_result = I2C_RESULT_NOT_READY;
static Bma510_Diagnostic diagnostic;

static Bma510_Result ReadRegisters(uint8_t reg, uint8_t *data, uint16_t size)
{
    diagnostic.reg = reg;
    diagnostic.write = false;
    last_bus_result = I2c_Transfer(bus_instance, BMA510_ADDRESS, &reg, 1U,
                                  data, size, BUS_TIMEOUT_MS);

    diagnostic.phase = I2c_LastPhase(bus_instance);

    return (last_bus_result == I2C_RESULT_OK) ? BMA510_RESULT_OK : BMA510_RESULT_BUS_ERROR;
}

static Bma510_Result WriteRegister(uint8_t reg, uint8_t value)
{
    diagnostic.reg = reg;
    diagnostic.write = true;
    const uint8_t data[2] = {reg, value};

    last_bus_result = I2c_Transfer(bus_instance, BMA510_ADDRESS, data, sizeof(data),
                                  NULL, 0U, BUS_TIMEOUT_MS);

    diagnostic.phase = I2c_LastPhase(bus_instance);

    return (last_bus_result == I2C_RESULT_OK) ? BMA510_RESULT_OK : BMA510_RESULT_BUS_ERROR;
}

/* 多等待一个 tick，避免毫秒计数相位使等待时间短于手册要求。 */
static bool WaitTicks(uint32_t ticks)
{
    const uint32_t start = Timebase_NowMs();
    uint32_t previous = start;
    uint32_t stagnant = 0U;

    while (!Timebase_Elapsed(start, ticks))
    {
        const uint32_t now = Timebase_NowMs();

        if (now != previous)
        {
            previous = now;
            stagnant = 0U;
        }
        else if (++stagnant >= MAX_STAGNANT_POLLS)
        {
            return false;
        }
    }

    return true;
}

/* 当前 I2C 驱动在 NACK 后释放实例。仅在手册规定的协议选择、
 * 软复位两个位置允许恢复，不将其他 NACK 当作成功。
 */
static Bma510_Result ExpectedNack(const I2c_Config *config, uint32_t wait_ticks)
{
    const I2c_Result result = last_bus_result;

    if ((result != I2C_RESULT_OK) && (result != I2C_RESULT_NACK))
    {
        return BMA510_RESULT_BUS_ERROR;
    }

    if (!WaitTicks(wait_ticks))
    {
        return BMA510_RESULT_TIMEOUT;
    }

    if ((result == I2C_RESULT_NACK) && !I2c_Init(config))
    {
        return BMA510_RESULT_BUS_ERROR;
    }

    return BMA510_RESULT_OK;
}

static Bma510_Result SelectI2c(const I2c_Config *config)
{
    uint8_t id;

    /* 上电或软复位后的第一次事务选择协议，返回值无效。 */
    (void)ReadRegisters(REG_CHIP_ID, &id, 1U);
    Bma510_Result result = ExpectedNack(config, REGISTER_WAIT_TICKS);

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    result = ReadRegisters(REG_CHIP_ID, &id, 1U);

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    return (id == BMA510_CHIP_ID) ? BMA510_RESULT_OK : BMA510_RESULT_WRONG_ID;
}

static Bma510_Result CheckIdentityHealth(void)
{
    uint8_t value;
    Bma510_Result result = ReadRegisters(REG_CHIP_ID, &value, 1U);

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    if (value != BMA510_CHIP_ID)
    {
        return BMA510_RESULT_WRONG_ID;
    }

    result = ReadRegisters(REG_HEALTH_STATUS, &value, 1U);

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    return ((value & HEALTH_MASK) == HEALTH_OK) ? BMA510_RESULT_OK : BMA510_RESULT_HEALTH_ERROR;
}

static Bma510_Result WriteConfig(uint8_t reg, uint8_t value)
{
    const Bma510_Result result = WriteRegister(reg, value);

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    return WaitTicks(REGISTER_WAIT_TICKS) ? BMA510_RESULT_OK : BMA510_RESULT_TIMEOUT;
}

/* Figure 1 / §5.2.1.1：I2C 模式需使 INT2 成为输出，避免误选 SPI。
 * 本驱动不使用 INT2 中断；确认复位后的四个映射寄存器均无事件映射，
 * 再设置低有效锁存输出（无映射时空闲高），与未用 INT2 接 VDD 相容。
 */
static Bma510_Result ConfigureInt2(void)
{
    uint8_t mapping[4];
    Bma510_Result result = ReadRegisters(REG_INT_MAP_0, mapping, sizeof(mapping));

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    for (uint8_t index = 0U; index < sizeof(mapping); ++index)
    {
        if (mapping[index] != 0U)
        {
            return BMA510_RESULT_CONFIG_ERROR;
        }
    }

    result = WriteConfig(REG_INT2_CONF, INT2_IDLE_HIGH_OUTPUT);

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    uint8_t value;
    result = ReadRegisters(REG_INT2_CONF, &value, 1U);

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    return (value == INT2_IDLE_HIGH_OUTPUT) ? BMA510_RESULT_OK : BMA510_RESULT_CONFIG_ERROR;
}

static Bma510_Result CheckConfig(void)
{
    uint8_t config[3];
    Bma510_Result result = ReadRegisters(REG_ACC_CONF_0, config, sizeof(config));

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    if (((config[0] & 0x0FU) != ACC_ENABLE) ||
        (config[1] != acc_conf_1) || ((config[2] & 0x9FU) != acc_conf_2))
    {
        return BMA510_RESULT_CONFIG_ERROR;
    }

    uint8_t status;
    result = ReadRegisters(REG_CONFIG_STATUS, &status, 1U);

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    return ((status & ACC_CONFIG_ERROR) == 0U) ? BMA510_RESULT_OK : BMA510_RESULT_CONFIG_ERROR;
}

static Bma510_Result ApplyConfig(void)
{
    /* §3 Figure 6：先禁用，再修改采样配置，最后重新启用。 */
    Bma510_Result result = WriteConfig(REG_ACC_CONF_0, ACC_DISABLE);

    if (result == BMA510_RESULT_OK)
    {
        result = WriteConfig(REG_ACC_CONF_1, acc_conf_1);
    }

    if (result == BMA510_RESULT_OK)
    {
        result = WriteConfig(REG_ACC_CONF_2, acc_conf_2);
    }

    if (result == BMA510_RESULT_OK)
    {
        /* W1C：仅清除旧加速度就绪标志，不影响温度标志。 */
        result = WriteConfig(REG_SENSOR_STATUS, ACC_DATA_READY);
    }

    if (result == BMA510_RESULT_OK)
    {
        result = WriteConfig(REG_ACC_CONF_0, ACC_ENABLE);
    }

    return (result == BMA510_RESULT_OK) ? CheckConfig() : result;
}

static uint16_t RawWord(const uint8_t *data)
{
    return (uint16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8U));
}

static int16_t DecodeWord(uint16_t word)
{
    /* 显式二进制补码转换，避免超出 int16_t 范围的无符号强制转换。 */
    const int32_t value = ((word & 0x8000U) != 0U) ?
                          ((int32_t)word - INT32_C(65536)) : (int32_t)word;

    return (int16_t)value;
}

static Bma510_Result ReadSample(Bma510_Sample *sample)
{
    uint8_t status[2];
    Bma510_Result result = ReadRegisters(REG_CONFIG_STATUS, status, sizeof(status));

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    if ((status[0] & ACC_CONFIG_ERROR) != 0U)
    {
        return BMA510_RESULT_CONFIG_ERROR;
    }

    if ((status[1] & (SENSOR_READY | ACC_DATA_READY)) != (SENSOR_READY | ACC_DATA_READY))
    {
        return BMA510_RESULT_NO_DATA;
    }

    /* 先确认并清除本次就绪标志，再连续读取全部六字节。
     * 若读取期间产生新样本，可能合并或重复观察；不是 FIFO 逐样本协议。
     */
    result = WriteRegister(REG_SENSOR_STATUS, ACC_DATA_READY);

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    uint8_t raw[6];
    result = ReadRegisters(REG_ACC_DATA_0, raw, sizeof(raw));

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    const uint16_t x = RawWord(&raw[0]);
    const uint16_t y = RawWord(&raw[2]);
    const uint16_t z = RawWord(&raw[4]);

    /* §4.2.1：0x8000 是无效值，不是正常的负满量程。 */
    if ((x == ACC_INVALID_RAW) || (y == ACC_INVALID_RAW) || (z == ACC_INVALID_RAW))
    {
        return BMA510_RESULT_INVALID_DATA;
    }

    const Bma510_Sample valid =
    {
        .x = DecodeWord(x),
        .y = DecodeWord(y),
        .z = DecodeWord(z),
        .range_g = range_g,
        .read_ms = Timebase_NowMs()
    };

    *sample = valid;

    return BMA510_RESULT_OK;
}

static Bma510_Result WaitFirstSample(void)
{
    const uint32_t start = Timebase_NowMs();

    do
    {
        Bma510_Sample sample;
        const Bma510_Result result = ReadSample(&sample);

        if ((result != BMA510_RESULT_NO_DATA) && (result != BMA510_RESULT_INVALID_DATA))
        {
            return result;
        }

        if (!WaitTicks(REGISTER_WAIT_TICKS))
        {
            return BMA510_RESULT_TIMEOUT;
        }
    } while (!Timebase_Elapsed(start, FIRST_SAMPLE_TIMEOUT_MS));

    return BMA510_RESULT_TIMEOUT;
}

Bma510_Result Bma510_Init(const Bma510_Config *config)
{
    if ((config == NULL) || (config->bus_config == NULL) ||
        ((config->odr_hz != 50U) && (config->odr_hz != 100U) && (config->odr_hz != 200U)) ||
        ((config->range_g != 2U) && (config->range_g != 4U) &&
         (config->range_g != 8U) && (config->range_g != 16U)))
    {
        return BMA510_RESULT_INVALID_ARGUMENT;
    }

    if (!Timebase_IsReady() || !Interrupt_CanWait())
    {
        return BMA510_RESULT_NOT_READY;
    }

    ready = false;
    diagnostic = (Bma510_Diagnostic){0};
    diagnostic.stage = BMA510_STAGE_STARTUP;
    diagnostic.reset_bus_result = I2C_RESULT_NOT_READY;
    last_bus_result = I2C_RESULT_NOT_READY;
    bus_instance = config->bus_config->instance;
    range_g = config->range_g;
    const uint8_t odr = (config->odr_hz == 50U) ? 5U : ((config->odr_hz == 100U) ? 6U : 7U);
    const uint8_t range = (range_g == 2U) ? 0U : ((range_g == 4U) ? 1U : ((range_g == 8U) ? 2U : 3U));
    acc_conf_1 = (uint8_t)(ACC_HPM_NORMAL_FILTER | odr);
    acc_conf_2 = (uint8_t)(ACC_LOW_NOISE_ROLLOFF_60DB | range);

    if (!WaitTicks(STARTUP_WAIT_TICKS))
    {
        return BMA510_RESULT_TIMEOUT;
    }

    I2c_Config startup_bus = *config->bus_config;

    if (config->reset_via_gpio)
    {
        startup_bus.software_mode = true;
    }

    if (!I2c_Init(&startup_bus))
    {
        return BMA510_RESULT_BUS_ERROR;
    }

    diagnostic.stage = BMA510_STAGE_SELECT;
    Bma510_Result result = SelectI2c(&startup_bus);

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    /* ACC_CONF_0 复位值为0x0F。先禁用并回读，建立复位发生的独立证据。
     * 仅靠CMD的NACK无法区分地址NACK与复位命令执行。
     */
    diagnostic.stage = BMA510_STAGE_RESET_PREPARE;
    result = WriteConfig(REG_ACC_CONF_0, ACC_DISABLE);
    uint8_t marker;

    if (result == BMA510_RESULT_OK)
    {
        result = ReadRegisters(REG_ACC_CONF_0, &marker, 1U);
    }

    if (result != BMA510_RESULT_OK)
    {
        return result;
    }

    if ((marker & 0x0FU) != ACC_DISABLE)
    {
        return BMA510_RESULT_CONFIG_ERROR;
    }

    diagnostic.stage = BMA510_STAGE_RESET;
    (void)WriteRegister(REG_CMD, CMD_SOFT_RESET);
    diagnostic.reset_bus_result = last_bus_result;

    if ((last_bus_result != I2C_RESULT_OK) && (last_bus_result != I2C_RESULT_NACK))
    {
        return BMA510_RESULT_BUS_ERROR;
    }

    /* NACK时传输层已释放实例；OK时显式释放，等待复位后再切回运行期总线。 */
    if ((last_bus_result == I2C_RESULT_OK) && !I2c_Deinit(bus_instance))
    {
        return BMA510_RESULT_BUS_ERROR;
    }

    if (!WaitTicks(STARTUP_WAIT_TICKS))
    {
        return BMA510_RESULT_TIMEOUT;
    }

    diagnostic.stage = BMA510_STAGE_RESELECT;

    if (!I2c_Init(config->bus_config))
    {
        last_bus_result = I2C_RESULT_NOT_READY;
        return BMA510_RESULT_BUS_ERROR;
    }

    result = SelectI2c(config->bus_config);

    if (result == BMA510_RESULT_OK)
    {
        diagnostic.stage = BMA510_STAGE_RESET_VERIFY;
        result = ReadRegisters(REG_ACC_CONF_0, &marker, 1U);

        if ((result == BMA510_RESULT_OK) && ((marker & 0x0FU) != ACC_ENABLE))
        {
            result = BMA510_RESULT_CONFIG_ERROR;
        }
    }

    if (result == BMA510_RESULT_OK)
    {
        diagnostic.stage = BMA510_STAGE_HEALTH;
        result = CheckIdentityHealth();
    }

    if (result == BMA510_RESULT_OK)
    {
        diagnostic.stage = BMA510_STAGE_INT2;
        result = ConfigureInt2();
    }

    if (result == BMA510_RESULT_OK)
    {
        diagnostic.stage = BMA510_STAGE_CONFIG;
        result = ApplyConfig();
    }

    if (result == BMA510_RESULT_OK)
    {
        diagnostic.stage = BMA510_STAGE_FIRST_SAMPLE;
        result = WaitFirstSample();
    }

    ready = (result == BMA510_RESULT_OK);

    if (ready)
    {
        diagnostic.stage = BMA510_STAGE_READY;
    }

    return result;
}

Bma510_Result Bma510_ReadRaw(Bma510_Sample *sample)
{
    if (sample == NULL)
    {
        return BMA510_RESULT_INVALID_ARGUMENT;
    }

    if (!ready || !Timebase_IsReady() || !Interrupt_CanWait())
    {
        return BMA510_RESULT_NOT_READY;
    }

    diagnostic.stage = BMA510_STAGE_SAMPLE;
    const Bma510_Result result = ReadSample(sample);

    if ((result != BMA510_RESULT_OK) && (result != BMA510_RESULT_NO_DATA) &&
        (result != BMA510_RESULT_INVALID_DATA))
    {
        ready = false;
    }

    return result;
}

Bma510_Result Bma510_CheckHealth(void)
{
    if (!ready || !Timebase_IsReady() || !Interrupt_CanWait())
    {
        return BMA510_RESULT_NOT_READY;
    }

    diagnostic.stage = BMA510_STAGE_HEALTH;
    Bma510_Result result = CheckIdentityHealth();

    if (result == BMA510_RESULT_OK)
    {
        diagnostic.stage = BMA510_STAGE_CONFIG;
        result = CheckConfig();
    }

    if (result != BMA510_RESULT_OK)
    {
        ready = false;
    }

    return result;
}

I2c_Result Bma510_LastBusResult(void)
{
    return last_bus_result;
}

Bma510_Diagnostic Bma510_GetDiagnostic(void)
{
    return diagnostic;
}
