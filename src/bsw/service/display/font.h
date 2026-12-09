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
    uint16_t rows[12];   /* 每行低 width 位，最高有效位在左侧。 */
} Font_Glyph;

/** @brief 获取 ASCII 5×7 或中文 12×12 点阵；未知字符使用问号；glyph 非空。 */
void Font_GetGlyph(uint32_t codepoint, Font_Glyph *glyph);

#endif /* BSW_SERVICE_FONT_H */
