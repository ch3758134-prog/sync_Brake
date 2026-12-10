/**
 * @file st7565r.h
 * @brief HD26675T 单色 LCD 的 ST7565R 四线串行设备接口。
 */
#ifndef BSW_DEVICE_ST7565R_H
#define BSW_DEVICE_ST7565R_H

#include <stdbool.h>
#include <stdint.h>

#define ST7565R_WIDTH        (128U)
#define ST7565R_PAGE_COUNT   (8U)
#define ST7565R_MAX_OFFSET   (4U)
#define ST7565R_MAX_START_LINE (63U)
#define ST7565R_MAX_CONTRAST (30U)

typedef struct
{
    uint8_t cs;
    uint8_t reset;
    uint8_t a0;
    uint8_t scl;
    uint8_t sda;
    uint8_t contrast;
    uint8_t resistor_ratio_code; /* V0 稳压器 3 位选择码；需按模组偏压验证。 */
    bool bias_1_7;               /* false: 1/9；true: 1/7。 */
    uint8_t column_offset;
    uint8_t start_line;  /* RAM 起始行 0～63，独立于 SEG/COM 和列偏移。 */
    bool segment_reverse;
    bool common_reverse;
    /* 两个回调均为空时使用 GPIO SPI；否则由板级提供同步传输。 */
    bool (*transport_init)(void);
    bool (*transport_write)(const uint8_t *data, uint16_t length);
} St7565r_Config;

/** @brief GPIO/Timebase 就绪后主循环初始化，清除 RAM 后开启显示；仅确认发送成功。 */
bool St7565r_Init(const St7565r_Config *config);

/** @brief 主循环写入一页 128 字节；内部补齐不可见列，不持有调用方缓冲。 */
bool St7565r_WritePage(uint8_t page, const uint8_t data[ST7565R_WIDTH]);

/** @brief 清除全部八个显示页；同步执行，仅启动或隔离台架使用。 */
bool St7565r_Clear(void);

/** @brief 设置电子音量 0～30，限制在当前模组首次验证窗口内。 */
bool St7565r_SetContrast(uint8_t contrast);

/** @brief 设置 SEG/COM 方向及 0～4 列偏移，调用方随后重新刷新全部页面。 */
bool St7565r_SetOrientation(bool segment_reverse, bool common_reverse, uint8_t column_offset);

/** @brief 设置显示起始行 0～63；不修改 RAM 内容，不需要重写帧缓冲。 */
bool St7565r_SetStartLine(uint8_t start_line);

#endif /* BSW_DEVICE_ST7565R_H */
