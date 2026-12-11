/**
 * @file display.c
 * @brief 1 KB 页式帧缓冲、绘图及增量刷新。
 */

#include "display.h"

#include <stddef.h>
#include <string.h>

#include "font.h"
#include "st7565r.h"

_Static_assert(DISPLAY_WIDTH == ST7565R_WIDTH, "LCD width");
_Static_assert(DISPLAY_HEIGHT == ST7565R_PAGE_COUNT * 8U, "LCD height");

static uint8_t frame[ST7565R_PAGE_COUNT][DISPLAY_WIDTH];
/* 已成功发送的页副本用于排除清屏重绘产生的虚假脏页；不代表面板读回。 */
static uint8_t sent_frame[ST7565R_PAGE_COUNT][DISPLAY_WIDTH];
static uint8_t valid_pages;
static uint8_t dirty_pages = UINT8_MAX;

/* ST7565R 每个字节对应一列的8个垂直像素，只更新实际变化的字节。 */
static void ApplyMask(uint8_t page, uint16_t column, uint8_t mask, bool on)
{
    const uint8_t old = frame[page][column];
    const uint8_t value = on ? (uint8_t)(old | mask) : (uint8_t)(old & ~mask);

    if (value != old)
    {
        frame[page][column] = value;
        dirty_pages |= (uint8_t)(1U << page);
    }
}

void Display_Clear(bool on)
{
    const uint8_t value = on ? UINT8_MAX : 0U;

    for (uint8_t page = 0U; page < ST7565R_PAGE_COUNT; ++page)
    {
        for (uint8_t column = 0U; column < DISPLAY_WIDTH; ++column)
        {
            if (frame[page][column] != value)
            {
                frame[page][column] = value;
                dirty_pages |= (uint8_t)(1U << page);
            }
        }
    }
}

void Display_Pixel(uint16_t x, uint16_t y, bool on)
{
    if ((x >= DISPLAY_WIDTH) || (y >= DISPLAY_HEIGHT))
    {
        return;
    }

    const uint8_t page = (uint8_t)(y / 8U);
    const uint8_t bit = (uint8_t)(1U << (y % 8U));
    ApplyMask(page, x, bit, on);
}

void Display_Line(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, bool on)
{
    int16_t x = x0;
    int16_t y = y0;
    const int16_t dx = (x1 >= x0) ? (int16_t)(x1 - x0) : (int16_t)(x0 - x1);
    const int16_t dy = (y1 >= y0) ? (int16_t)(y0 - y1) : (int16_t)(y1 - y0);
    const int16_t sx = (x0 < x1) ? 1 : -1;
    const int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t error = dx + dy;

    for (;;)
    {
        Display_Pixel((uint16_t)x, (uint16_t)y, on);

        if ((x == x1) && (y == y1))
        {
            break;
        }

        const int16_t twice = (int16_t)(2 * error);

        if (twice >= dy)
        {
            error += dy;
            x += sx;
        }

        if (twice <= dx)
        {
            error += dx;
            y += sy;
        }
    }
}

/* 填充区域按页生成掩码；裁剪后仍保留首尾页区域外的像素。 */
static void FillRect(uint8_t x, uint8_t y, uint16_t right, uint16_t bottom, bool on)
{
    right = (right > DISPLAY_WIDTH) ? DISPLAY_WIDTH : right;
    bottom = (bottom > DISPLAY_HEIGHT) ? DISPLAY_HEIGHT : bottom;

    if (((uint16_t)x >= right) || ((uint16_t)y >= bottom))
    {
        return;
    }

    const uint8_t first = (uint8_t)(y / 8U);
    const uint8_t last = (uint8_t)((bottom - 1U) / 8U);

    for (uint8_t page = first; page <= last; ++page)
    {
        const uint8_t low = (page == first) ? (uint8_t)(y % 8U) : 0U;
        const uint8_t high = (page == last) ? (uint8_t)((bottom - 1U) % 8U) : 7U;
        const uint8_t mask = (uint8_t)((UINT32_C(0xFF) << low) & (UINT32_C(0xFF) >> (7U - high)));

        for (uint16_t col = x; col < right; ++col)
        {
            ApplyMask(page, col, mask, on);
        }
    }
}

void Display_Rect(uint8_t x, uint8_t y, uint8_t width, uint8_t height, bool filled, bool on)
{
    const uint16_t right = (uint16_t)x + width;
    const uint16_t bottom = (uint16_t)y + height;

    if (filled)
    {
        FillRect(x, y, right, bottom, on);
        return;
    }

    if ((width == 0U) || (height == 0U))
    {
        return;
    }

    /* 仅绘制四边，裁剪保持原始边界位置，不在裁剪处额外造边。 */
    FillRect(x, y, right, (uint16_t)y + 1U, on);
    FillRect(x, y, (uint16_t)x + 1U, bottom, on);

    if ((bottom - 1U) < DISPLAY_HEIGHT)
    {
        FillRect(x, (uint8_t)(bottom - 1U), right, bottom, on);
    }

    if ((right - 1U) < DISPLAY_WIDTH)
    {
        FillRect((uint8_t)(right - 1U), y, right, bottom, on);
    }
}

/* 有限字库仅需 ASCII 和三字节 UTF-8；非法/不支持字节消费一个并显示问号。 */
static uint32_t NextCodepoint(const char **text)
{
    const uint8_t *bytes = (const uint8_t *)*text;
    uint32_t code = bytes[0];
    ++(*text);

    if (code < 128U)
    {
        return code;
    }

    if (((code & 0xF0U) == 0xE0U) && ((bytes[1] & 0xC0U) == 0x80U) &&
        ((bytes[2] & 0xC0U) == 0x80U))
    {
        *text += 2;
        return ((code & 0x0FU) << 12U) | ((uint32_t)(bytes[1] & 0x3FU) << 6U) | (bytes[2] & 0x3FU);
    }

    return '?';
}

/* 每个字形列先生成页掩码，再横向复制放大；前景/裁剪语义与原逐像素实现一致。 */
static void DrawGlyph(uint16_t x, uint16_t y, const Font_Glyph *glyph, uint8_t scale, bool on)
{
    if ((x >= DISPLAY_WIDTH) || (y >= DISPLAY_HEIGHT))
    {
        return;
    }

    const uint16_t bottom = y + (uint16_t)glyph->height * scale;
    const uint16_t clipped_bottom = (bottom > DISPLAY_HEIGHT) ? DISPLAY_HEIGHT : bottom;
    const uint8_t first = (uint8_t)(y / 8U);
    const uint8_t last = (uint8_t)((clipped_bottom - 1U) / 8U);

    for (uint8_t col = 0U; col < glyph->width; ++col)
    {
        const uint16_t left = x + (uint16_t)col * scale;

        if (left >= DISPLAY_WIDTH)
        {
            break;
        }

        uint8_t masks[ST7565R_PAGE_COUNT] = {0};
        const uint16_t bit = (uint16_t)(1U << (glyph->width - col - 1U));

        for (uint8_t row = 0U; row < glyph->height; ++row)
        {
            const uint16_t top = y + (uint16_t)row * scale;

            if (top >= clipped_bottom)
            {
                break;
            }

            if ((glyph->rows[row] & bit) != 0U)
            {
                for (uint8_t dy = 0U; (dy < scale) && (top + dy < clipped_bottom); ++dy)
                {
                    const uint16_t py = top + dy;
                    masks[py / 8U] |= (uint8_t)(1U << (py % 8U));
                }
            }
        }

        for (uint8_t page = first; page <= last; ++page)
        {
            if (masks[page] != 0U)
            {
                for (uint8_t dx = 0U; (dx < scale) && (left + dx < DISPLAY_WIDTH); ++dx)
                {
                    ApplyMask(page, left + dx, masks[page], on);
                }
            }
        }
    }
}

void Display_Text(uint8_t x, uint8_t y, const char *text, uint8_t scale, bool on)
{
    if ((text == NULL) || (scale == 0U) || (scale > 4U))
    {
        return;
    }

    uint16_t left = x;

    while ((*text != '\0') && (left < DISPLAY_WIDTH))
    {
        Font_Glyph glyph;
        Font_GetGlyph(NextCodepoint(&text), &glyph);
        DrawGlyph(left, y, &glyph, scale, on);
        left += (uint16_t)(glyph.width + 1U) * scale;
    }
}

void Display_Digit(uint8_t x, uint8_t y, uint8_t digit, bool on)
{
    Font_Glyph glyph;
    Font_GetDigit(digit, &glyph);
    DrawGlyph(x, y, &glyph, 1U, on);
}

void Display_Invalidate(void)
{
    valid_pages = 0U;
    dirty_pages = UINT8_MAX;
}

bool Display_HasPending(void)
{
    return dirty_pages != 0U;
}

bool Display_FlushNext(void)
{
    for (uint8_t page = 0U; page < ST7565R_PAGE_COUNT; ++page)
    {
        const uint8_t bit = (uint8_t)(1U << page);

        if ((dirty_pages & bit) != 0U)
        {
            if (((valid_pages & bit) != 0U) &&
                (memcmp(frame[page], sent_frame[page], DISPLAY_WIDTH) == 0))
            {
                dirty_pages &= (uint8_t)~bit;
                continue;
            }

            if (!St7565r_WritePage(page, frame[page]))
            {
                return false;
            }

            memcpy(sent_frame[page], frame[page], DISPLAY_WIDTH);
            valid_pages |= bit;
            dirty_pages &= (uint8_t)~bit;
            break;
        }
    }

    return true;
}
