/**
 * @file lcd_host_test.c
 * @brief HMI 请求、状态约束和按页刷新 Host 回归；不验证真实硬件。
 */

#include <assert.h>
#include <stddef.h>

#include "lcd_ui.h"
#include "display.h"
#include "st7565r.h"

static unsigned writes;
static bool fail;

bool St7565r_WritePage(uint8_t page, const uint8_t data[ST7565R_WIDTH])
{
    assert(page < ST7565R_PAGE_COUNT);
    assert(data != NULL);
    ++writes;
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

int main(void)
{
    const LcdUi_Model model = {5U, 2U, LCD_UI_READY};
    LcdUi_Request request;
    LcdUi_Reset();
    assert(LcdUi_Render(&model));
    Flush();
    assert(writes == 8U);
    assert(LcdUi_Render(&model));
    Flush();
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
    const LcdUi_Model braking = {5U, 2U, LCD_UI_BRAKING};
    assert(!LcdUi_OnAction(LCD_UI_PLUS, &braking, &request));
    const LcdUi_Model fault = {5U, 2U, LCD_UI_FAULT};
    assert(!LcdUi_OnAction(LCD_UI_CONFIRM, &fault, &request));
    const LcdUi_Model maximum = {10U, 2U, LCD_UI_READY};
    LcdUi_Reset();
    assert(LcdUi_OnAction(LCD_UI_PLUS, &maximum, &request));
    assert(request.type == LCD_UI_REQUEST_NONE);
    Display_Invalidate();
    fail = true;
    assert(!Display_FlushNext());
    assert(Display_HasPending());
    fail = false;
    Flush();
    return 0;
}
