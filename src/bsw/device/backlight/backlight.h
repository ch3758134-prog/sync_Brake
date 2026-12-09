/**
 * @file backlight.h
 * @brief RGB 背光开关设备接口，控制外部限流开关电路，不直接驱动 LED。
 */
#ifndef BSW_DEVICE_BACKLIGHT_H
#define BSW_DEVICE_BACKLIGHT_H

#include <stdbool.h>
#include <stdint.h>

#define BACKLIGHT_RED   (1U)
#define BACKLIGHT_GREEN (2U)
#define BACKLIGHT_BLUE  (4U)

typedef struct
{
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    bool red_active_high;
    bool green_active_high;
    bool blue_active_high;
    bool enabled;   /* 软件使能配置，不代表外部电路已经实测。 */
    uint8_t max_active_channels;  /* 按已验证供电能力限制同时开启的通道数 1～3。 */
} Backlight_Config;

/** @brief 软件使能且 GPIO 默认关闭时初始化；调用方保证外部电路适用。 */
bool Backlight_Init(const Backlight_Config *config);

/** @brief 设置 RGB 位掩码 0～7；超出板级同时点亮限制时拒绝且保持原状态。 */
bool Backlight_Set(uint8_t mask);

#endif /* BSW_DEVICE_BACKLIGHT_H */
