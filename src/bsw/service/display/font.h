/**
 * @file font.h
 * @brief 显示用定宽 ASCII 与有限中文点阵。
 */
#ifndef BSW_SERVICE_FONT_H
#define BSW_SERVICE_FONT_H

#include <stdint.h>

typedef struct
{
    uint8_t width;
    uint8_t height;
    uint16_t rows[22];   /* 每行低 width 位，最高有效位在左侧。 */
} Font_Glyph;

/** @brief 获取 ASCII 5×7 或中文 16×16 点阵；未知字符使用问号；glyph 非空。 */
void Font_GetGlyph(uint32_t codepoint, Font_Glyph *glyph);

/** @brief 获取独立 14×22 数字；超出0～9返回问号；glyph 非空。 */
void Font_GetDigit(uint8_t digit, Font_Glyph *glyph);

#endif /* BSW_SERVICE_FONT_H */
