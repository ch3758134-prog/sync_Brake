/**
 * @file st7565r.c
 * @brief ST7565R Ver.1.7c §31～34、41～52、64 页，只写串行协议，支持板级硬件 SPI 或 GPIO SPI。
 */

#include "st7565r.h"

#include <stddef.h>

#include "gpio.h"
#include "interrupt.h"
#include "timebase.h"

#define RAM_COLUMNS       (132U)
#define WAIT_POLL_LIMIT   (2000000U)
#define CMD_DISPLAY_OFF   (0xAEU)
#define CMD_DISPLAY_ON    (0xAFU)
#define CMD_NORMAL_RAM    (0xA4U)
#define CMD_NORMAL_PIXEL  (0xA6U)
#define CMD_BIAS_1_9      (0xA2U)
#define CMD_BIAS_1_7      (0xA3U)
#define CMD_RESISTOR_BASE (0x20U)
#define CMD_VOLUME        (0x81U)
#define CMD_BOOSTER       (0xF8U)
#define CMD_POWER_ALL     (0x2FU)
#define CMD_START_LINE    (0x40U)

static St7565r_Config panel;
static bool ready;

/* 最少等待 n-1 ms；独立轮询次数防止时基停滞时无限等待。 */
static bool WaitTicks(uint32_t ticks)
{
    const uint32_t start = Timebase_NowMs();

    for (uint32_t poll = 0U; poll < WAIT_POLL_LIMIT; ++poll)
    {
        if (Timebase_Elapsed(start, ticks))
        {
            return true;
        }
    }

    return false;
}

static bool Idle(void)
{
    const bool cs = Gpio_Write(panel.cs, true);
    const bool scl = (panel.transport_write != NULL) || Gpio_Write(panel.scl, false);

    return cs && scl;
}

static bool Begin(bool data)
{
    return Idle() && Gpio_Write(panel.a0, data) && Gpio_Write(panel.cs, false);
}

/* MSB 优先，上升沿采样；24 MHz Core 下 GPIO 调用提供时序间隔，实际波形待测。 */
static bool WriteByte(uint8_t value)
{
    for (uint8_t bit = 0U; bit < 8U; ++bit)
    {
        if (!Gpio_Write(panel.sda, (value & 0x80U) != 0U) ||
            !Gpio_Write(panel.scl, true) || !Gpio_Write(panel.scl, false))
        {
            return false;
        }

        value = (uint8_t)(value << 1U);
    }

    return true;
}

static bool End(bool sent)
{
    const bool idle = Idle();

    if (!sent || !idle)
    {
        ready = false;
        return false;
    }

    return true;
}

/* 传输返回后最后一位必须已经发送完成，才能释放 CS 或改变 A0。 */
static bool Transfer(const uint8_t *data, uint16_t length, bool is_data)
{
    bool sent = Begin(is_data);

    if (sent && (panel.transport_write != NULL))
    {
        sent = panel.transport_write(data, length);
    }
    else
    {
        for (uint16_t index = 0U; sent && (index < length); ++index)
        {
            sent = WriteByte(data[index]);
        }
    }

    return End(sent);
}

static bool Commands(const uint8_t *data, uint8_t length)
{
    return Transfer(data, length, false);
}

static bool WritePage(uint8_t page, const uint8_t *data)
{
    const uint8_t address[] = {(uint8_t)(0xB0U | page), 0x10U, 0x00U};

    if (!Commands(address, sizeof(address)))
    {
        return false;
    }

    uint8_t page_data[RAM_COLUMNS] = {0};

    /* 每次覆盖全部 132 列，偏移改变时也不会遗留隐藏列旧像素。 */
    if (data != NULL)
    {
        for (uint8_t column = 0U; column < ST7565R_WIDTH; ++column)
        {
            page_data[panel.column_offset + column] = data[column];
        }
    }

    return Transfer(page_data, RAM_COLUMNS, true);
}

static bool ClearRam(void)
{
    /* 初始化流程要求清除 Page 0～8，最后一页为未使用的 ICON RAM。 */
    for (uint8_t page = 0U; page <= ST7565R_PAGE_COUNT; ++page)
    {
        if (!WritePage(page, NULL))
        {
            return false;
        }
    }

    return true;
}

bool St7565r_Init(const St7565r_Config *config)
{
    if (ready || (config == NULL) || !Timebase_IsReady() || !Interrupt_CanWait() ||
        (config->contrast > ST7565R_MAX_CONTRAST) || (config->column_offset > ST7565R_MAX_OFFSET) ||
        (config->start_line > ST7565R_MAX_START_LINE) || (config->resistor_ratio_code > 7U) ||
        ((config->transport_init == NULL) != (config->transport_write == NULL)))
    {
        return false;
    }

    const uint8_t pins[] = {config->cs, config->reset, config->a0, config->scl, config->sda};

    for (uint8_t index = 0U; index < sizeof(pins); ++index)
    {
        for (uint8_t previous = 0U; previous < index; ++previous)
        {
            if (pins[index] == pins[previous])
            {
                return false;
            }
        }
    }

    panel = *config;

    /* 片选无效、屏幕仍处于复位期间配置硬件总线。 */
    if (!Gpio_Write(panel.cs, true) || !Gpio_Write(panel.reset, false) ||
        ((panel.transport_init != NULL) && !panel.transport_init()))
    {
        return false;
    }

    /* 板级初始 RESET 为低、CS 为高；供电稳定后才释放硬件复位。 */
    if (!Idle() || !Gpio_Write(panel.reset, false) || !WaitTicks(11U) ||
        !Gpio_Write(panel.reset, true) || !WaitTicks(2U))
    {
        return false;
    }

    const uint8_t setup[] =
    {
        CMD_DISPLAY_OFF,
        panel.bias_1_7 ? CMD_BIAS_1_7 : CMD_BIAS_1_9,
        panel.segment_reverse ? 0xA1U : 0xA0U,
        panel.common_reverse ? 0xC8U : 0xC0U,
        (uint8_t)(CMD_RESISTOR_BASE | panel.resistor_ratio_code),
        CMD_VOLUME,
        panel.contrast,
        CMD_BOOSTER,
        0x00U,
        CMD_POWER_ALL
    };

    /* 手册上电流程：复位后尽快配置并启动内部电源，再初始化 RAM。 */
    if (!Commands(setup, sizeof(setup)) || !WaitTicks(51U) || !ClearRam())
    {
        return false;
    }

    /* Ver.1.7c p.41：0x40 | 行地址。保持 RAM 绘图坐标不变。 */
    const uint8_t enable[] =
    {
        (uint8_t)(CMD_START_LINE | panel.start_line), CMD_NORMAL_RAM, CMD_NORMAL_PIXEL, CMD_DISPLAY_ON
    };
    ready = Commands(enable, sizeof(enable));

    return ready;
}

bool St7565r_WritePage(uint8_t page, const uint8_t data[ST7565R_WIDTH])
{
    return ready && Interrupt_CanWait() && (page < ST7565R_PAGE_COUNT) &&
           (data != NULL) && WritePage(page, data);
}

bool St7565r_Clear(void)
{
    return ready && Interrupt_CanWait() && ClearRam();
}

bool St7565r_SetContrast(uint8_t contrast)
{
    if (!ready || !Interrupt_CanWait() || (contrast > ST7565R_MAX_CONTRAST))
    {
        return false;
    }

    const uint8_t commands[] = {CMD_VOLUME, contrast};

    if (!Commands(commands, sizeof(commands)))
    {
        return false;
    }

    panel.contrast = contrast;

    return true;
}

bool St7565r_SetOrientation(bool segment_reverse, bool common_reverse, uint8_t column_offset)
{
    if (!ready || !Interrupt_CanWait() || (column_offset > ST7565R_MAX_OFFSET))
    {
        return false;
    }

    const uint8_t commands[] = {segment_reverse ? 0xA1U : 0xA0U, common_reverse ? 0xC8U : 0xC0U};

    if (!Commands(commands, sizeof(commands)))
    {
        return false;
    }

    panel.segment_reverse = segment_reverse;
    panel.common_reverse = common_reverse;
    panel.column_offset = column_offset;

    return true;
}

bool St7565r_SetStartLine(uint8_t start_line)
{
    if (!ready || !Interrupt_CanWait() || (start_line > ST7565R_MAX_START_LINE))
    {
        return false;
    }

    const uint8_t command = (uint8_t)(CMD_START_LINE | start_line);

    if (!Commands(&command, 1U))
    {
        return false;
    }

    panel.start_line = start_line;

    return true;
}
