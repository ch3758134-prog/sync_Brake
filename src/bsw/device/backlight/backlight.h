/**
 * @file backlight.h
 * @brief RGB 背光开关设备接口，控制已确认的外部限流开关电路。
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
    bool hardware_confirmed;
} Backlight_Config;

/** @brief 仅已确认硬件且 GPIO 默认关闭时允许绑定，初始化关闭三路。 */
bool Backlight_Init(const Backlight_Config *config);

/** @brief 设置 0～7 的 RGB 位掩码；仅主循环，不直接驱动 LED 电流。 */
bool Backlight_Set(uint8_t mask);

#endif /* BSW_DEVICE_BACKLIGHT_H */
