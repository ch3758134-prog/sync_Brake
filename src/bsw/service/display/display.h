/**
 * @file display.h
 * @brief 128×64 单色绘图与按页刷新服务。
 */
#ifndef BSW_SERVICE_DISPLAY_H
#define BSW_SERVICE_DISPLAY_H

#include <stdbool.h>
#include <stdint.h>

#define DISPLAY_WIDTH  (128U)
#define DISPLAY_HEIGHT (64U)

/* 单主循环、单帧缓冲；绘图仅改变 RAM，刷新通过正式设备接口。 */
void Display_Clear(bool on);
void Display_Pixel(uint16_t x, uint16_t y, bool on);
void Display_Line(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, bool on);
void Display_Rect(uint8_t x, uint8_t y, uint8_t width, uint8_t height, bool filled, bool on);

/** @brief 绘制 ASCII/有限 UTF-8 中文，scale 1～4，仅绘制字形前景；越界裁剪。 */
void Display_Text(uint8_t x, uint8_t y, const char *text, uint8_t scale, bool on);

/** @brief 绘制独立 14×22 数字字模，0～9；仅绘制前景，越界裁剪。 */
void Display_Digit(uint8_t x, uint8_t y, uint8_t digit, bool on);

/** @brief 标记全屏待刷新；每次 FlushNext 最多传输一页。 */
void Display_Invalidate(void);
bool Display_HasPending(void);
bool Display_FlushNext(void);

#endif /* BSW_SERVICE_DISPLAY_H */
