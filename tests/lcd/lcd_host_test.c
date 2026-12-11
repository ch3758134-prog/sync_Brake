/**
 * @file lcd_host_test.c
 * @brief HMI 请求、状态约束和按页刷新 Host 回归；不验证真实硬件。
 */

#include <assert.h>
#include <stddef.h>
#include <string.h>

#include "lcd_ui.h"
#include "display.h"
#include "font.h"
#include "st7565r.h"

static unsigned writes;
static bool fail;
static uint8_t pixels[ST7565R_PAGE_COUNT][ST7565R_WIDTH];

bool St7565r_WritePage(uint8_t page, const uint8_t data[ST7565R_WIDTH])
{
    assert(page < ST7565R_PAGE_COUNT);
    assert(data != NULL);
    ++writes;

    if (!fail)
    {
        memcpy(pixels[page], data, ST7565R_WIDTH);
    }

    return !fail;
}

static void Flush(void)
{
    for (unsigned count = 0U; Display_HasPending() && (count < 8U); ++count)
    {
        assert(Display_FlushNext());
    }

    assert(!Display_HasPending());
}

static bool Pixel(uint8_t x, uint8_t y)
{
    return (pixels[y / 8U][x] & (1U << (y % 8U))) != 0U;
}

/* 逐像素参考与页式快路径比较，覆盖非对齐、裁剪、清除与不同放大比例。 */
static void CheckFilledRect(uint8_t x, uint8_t y, uint8_t width, uint8_t height, bool on)
{
    Display_Clear(!on);
    Display_Rect(x, y, width, height, true, on);
    Flush();

    for (uint8_t py = 0U; py < DISPLAY_HEIGHT; ++py)
    {
        for (uint8_t px = 0U; px < DISPLAY_WIDTH; ++px)
        {
            const bool inside = (px >= x) && (px < (uint16_t)x + width) &&
                                (py >= y) && (py < (uint16_t)y + height);
            assert(Pixel(px, py) == (inside ? on : !on));
        }
    }
}

static void CheckGlyph(uint8_t x, uint8_t y, uint8_t scale, const char *text,
                       const Font_Glyph *glyph, bool on)
{
    Display_Clear(!on);

    if (text == NULL)
    {
        Display_Digit(x, y, 5U, on);
    }
    else
    {
        Display_Text(x, y, text, scale, on);
    }

    Flush();

    for (uint8_t py = 0U; py < DISPLAY_HEIGHT; ++py)
    {
        for (uint8_t px = 0U; px < DISPLAY_WIDTH; ++px)
        {
            bool ink = false;

            if ((px >= x) && (py >= y))
            {
                const uint16_t col = (px - x) / scale;
                const uint16_t row = (py - y) / scale;

                if ((col < glyph->width) && (row < glyph->height))
                {
                    ink = (glyph->rows[row] & (1U << (glyph->width - col - 1U))) != 0U;
                }
            }

            assert(Pixel(px, py) == (ink ? on : !on));
        }
    }
}

static void CheckPageDrawing(void)
{
    CheckFilledRect(6U, 13U, 96U, 14U, false);
    CheckFilledRect(0U, 0U, 128U, 10U, true);
    CheckFilledRect(124U, 61U, 20U, 20U, false);
    CheckFilledRect(129U, 64U, 10U, 10U, true);
    CheckFilledRect(8U, 7U, 0U, 8U, true);
    CheckFilledRect(8U, 7U, 8U, 0U, false);
    Font_Glyph glyph;
    Font_GetGlyph('5', &glyph);

    for (uint8_t scale = 1U; scale <= 4U; ++scale)
    {
        CheckGlyph(6U, 13U, scale, "5", &glyph, true);
        CheckGlyph(124U, 60U, scale, "5", &glyph, false);
    }

    Font_GetGlyph(0x7B49U, &glyph);
    CheckGlyph(7U, 5U, 1U, "等", &glyph, true);
    CheckGlyph(112U, 52U, 4U, "等", &glyph, false);
    Font_GetDigit(5U, &glyph);
    CheckGlyph(6U, 9U, 1U, NULL, &glyph, true);
    CheckGlyph(120U, 51U, 1U, NULL, &glyph, false);
}

int main(void)
{
    Font_Glyph glyph;
    Font_GetGlyph(0x7B49U, &glyph);
    assert(glyph.width == 16U);
    assert(glyph.height == 16U);
    assert(glyph.rows[0] == 0x1040U);

    /* 全量字库覆盖：实际登记的55个中文、46个ASCII及独立数字。 */
    static const uint16_t chinese_codes[] =
    {
        0x4E2DU, 0x4F5CU, 0x4FDDU, 0x505CU, 0x51FAU, 0x521DU, 0x5236U, 0x524DU, 0x529BU,
        0x52A8U, 0x5355U, 0x53D6U, 0x540EU, 0x56DEU, 0x590DU, 0x59CBU, 0x5B58U, 0x5DE5U,
        0x5DF2U, 0x5E38U, 0x5F02U, 0x5F53U, 0x6001U, 0x6062U, 0x62E9U, 0x6545U, 0x672AU,
        0x67E5U, 0x6863U, 0x68C0U, 0x6B63U, 0x6D88U, 0x6F14U, 0x72B6U, 0x786EU, 0x793AU,
        0x7B49U, 0x7EA7U, 0x7F6EU, 0x83DCU, 0x8BA4U, 0x8BBEU, 0x8BF7U, 0x8DEFU, 0x8F66U,
        0x8F93U, 0x8FD4U, 0x9009U, 0x914DU, 0x91CDU, 0x91CFU, 0x969CU, 0x9875U, 0x9996U,
        0x9ED8U,
    };

    for (unsigned index = 0U; index < sizeof(chinese_codes) / sizeof(chinese_codes[0]); ++index)
    {
        Font_GetGlyph(chinese_codes[index], &glyph);
        assert(glyph.width == 16U && glyph.height == 16U);
        uint16_t ink = 0U;

        for (uint8_t row = 0U; row < glyph.height; ++row)
        {
            /* 两侧留白与17像素字距共同隔离相邻汉字。 */
            assert((glyph.rows[row] & 0x8001U) == 0U);
            ink |= glyph.rows[row];
        }

        assert(ink != 0U);
    }

    static const char ascii_codes[] = "0123456789 !-./:+?><ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    for (unsigned index = 0U; ascii_codes[index] != '\0'; ++index)
    {
        Font_GetGlyph((uint32_t)ascii_codes[index], &glyph);
        assert(glyph.width == 5U && glyph.height == 7U);
        uint16_t ink = 0U;

        for (uint8_t row = 0U; row < glyph.height; ++row)
        {
            assert((glyph.rows[row] & 0xFFE0U) == 0U);
            ink |= glyph.rows[row];
        }

        assert((ink == 0U) == (ascii_codes[index] == ' '));
    }

    /* 检查修正的闭合部件末端与置字内部横画。 */
    Font_GetGlyph(0x4E2DU, &glyph);
    assert(glyph.rows[10] == 0x0180U);
    Font_GetGlyph(0x540EU, &glyph);
    assert(glyph.rows[14] == 0x2000U);
    Font_GetGlyph(0x56DEU, &glyph);
    assert(glyph.rows[13] == 0U);
    Font_GetGlyph(0x5F53U, &glyph);
    assert(glyph.rows[14] == 0U);
    Font_GetGlyph(0x6863U, &glyph);
    assert(glyph.rows[14] == 0x0800U);
    Font_GetGlyph(0x7F6EU, &glyph);
    assert(glyph.rows[9] == 0x0FF0U);
    assert(glyph.rows[10] == 0x0810U);
    assert(glyph.rows[11] == 0x0FF0U);
    Font_GetGlyph(0x9996U, &glyph);
    assert(glyph.rows[14] == 0U);
    Font_GetGlyph(0x9ED8U, &glyph);
    assert(glyph.rows[1] == 0x7F10U);

    /* 重、量的密集横画之间保留间隔，不改变字符宽度。 */
    Font_GetGlyph(0x91CDU, &glyph);
    assert(glyph.width == 16U && glyph.height == 16U);
    assert(glyph.rows[5] == 0x1FF8U);
    assert(glyph.rows[6] == 0x1108U);
    assert(glyph.rows[7] == 0x1FF8U);
    Font_GetGlyph(0x91CFU, &glyph);
    assert(glyph.width == 16U && glyph.height == 16U);
    assert(glyph.rows[1] == 0x1008U);
    assert(glyph.rows[3] == 0x1008U);
    assert(glyph.rows[5] == 0U);
    assert(glyph.rows[7] == 0x1108U);
    assert(glyph.rows[9] == 0x1108U);

    /* 查：日字内部两格及底横之间保留完整留白。 */
    Font_GetGlyph(0x67E5U, &glyph);
    assert(glyph.width == 16U && glyph.height == 16U);
    assert(glyph.rows[8] == 0x0FF0U);
    assert(glyph.rows[9] == 0x0810U);
    assert(glyph.rows[10] == 0x0FF0U);
    assert(glyph.rows[11] == 0x0810U);
    assert(glyph.rows[12] == 0x0FF0U);
    assert(glyph.rows[13] == 0U);
    assert(glyph.rows[14] == 0x3FFCU);

    for (uint8_t digit = 0U; digit < 10U; ++digit)
    {
        Font_GetDigit(digit, &glyph);
        assert(glyph.width == 14U);
        assert(glyph.height == 22U);
        uint16_t ink = 0U;

        for (uint8_t row = 0U; row < glyph.height; ++row)
        {
            assert((glyph.rows[row] & 0xC000U) == 0U);
            ink |= glyph.rows[row];
        }

        assert(ink != 0U);
    }

    const LcdUi_Model model = {5U, 2U, LCD_UI_READY, false, false};
    LcdUi_Request request;
    LcdUi_Reset();
    assert(LcdUi_Render(&model));
    Flush();
    assert(writes == 8U);
    assert(LcdUi_Render(&model));
    Flush();
    assert(writes == 8U);
    uint8_t baseline[ST7565R_PAGE_COUNT][ST7565R_WIDTH];
    memcpy(baseline, pixels, sizeof(baseline));
    assert(LcdUi_BeginRender(&model));
    for (unsigned part = 0U; part < 8U; ++part)
    {
        assert(LcdUi_RenderPending());
        LcdUi_RenderNext();
        assert(writes == 8U);
    }

    assert(!LcdUi_RenderPending());
    Flush();
    assert(memcmp(baseline, pixels, sizeof(baseline)) == 0);
    assert(writes == 8U);
    assert(LcdUi_OnAction(LCD_UI_PLUS, &model, &request));
    assert(request.type == LCD_UI_REQUEST_LEVEL);
    assert(request.value == 6U);
    assert(model.level == 5U);
    assert(LcdUi_OnAction(LCD_UI_CONFIRM, &model, &request));
    assert(LcdUi_OnAction(LCD_UI_CONFIRM, &model, &request));
    assert(LcdUi_OnAction(LCD_UI_PLUS, &model, &request));
    assert(LcdUi_OnAction(LCD_UI_CONFIRM, &model, &request));
    assert(request.type == LCD_UI_REQUEST_WEIGHT);
    assert(request.value == 3U);
    assert(model.weight_index == 2U);
    const LcdUi_Model braking = {5U, 2U, LCD_UI_BRAKING, false, false};
    assert(!LcdUi_OnAction(LCD_UI_PLUS, &braking, &request));
    const LcdUi_Model fault = {5U, 2U, LCD_UI_FAULT, false, false};
    assert(!LcdUi_OnAction(LCD_UI_CONFIRM, &fault, &request));
    const LcdUi_Model maximum = {10U, 2U, LCD_UI_READY, false, false};
    LcdUi_Reset();
    assert(LcdUi_OnAction(LCD_UI_PLUS, &maximum, &request));
    assert(request.type == LCD_UI_REQUEST_NONE);
    assert(LcdUi_Render(&maximum));
    Flush();
    assert(!Pixel(56U, 26U)); /* 等级标签与两位数字间的留白。 */
    assert(LcdUi_Render(&fault));
    Flush();
    assert(Pixel(6U, 30U));
    assert(Pixel(121U, 30U));
    assert(!Pixel(0U, 30U));
    const LcdUi_Model unconfigured = {5U, 2U, LCD_UI_UNCONFIGURED, false, false};
    LcdUi_Reset();
    assert(LcdUi_Render(&unconfigured));
    Flush();
    assert(Pixel(6U, 19U));
    assert(LcdUi_OnAction(LCD_UI_CONFIRM, &unconfigured, &request));
    assert(request.type == LCD_UI_REQUEST_NONE);
    assert(LcdUi_Render(&unconfigured));
    Flush();
    Display_Invalidate();
    fail = true;
    assert(!Display_FlushNext());
    assert(Display_HasPending());
    fail = false;
    Flush();
    CheckPageDrawing();
    Display_Clear(false);
    Display_Rect(125U, 61U, 10U, 10U, false, true);
    Flush();
    assert(Pixel(125U, 63U) && Pixel(127U, 61U) && !Pixel(127U, 63U));
    Display_Clear(false);
    Display_Rect(2U, 3U, 1U, 1U, false, true);
    Flush();
    assert(Pixel(2U, 3U) && !Pixel(3U, 3U));
    return 0;
}
