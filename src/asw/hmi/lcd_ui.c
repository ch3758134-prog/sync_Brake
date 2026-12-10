/**
 * @file lcd_ui.c
 * @brief 128×64 页面布局、导航及用户参数请求；不写入业务模型。
 */

#include "lcd_ui.h"

#include <stddef.h>

#include "display.h"

#define WEIGHT_COUNT (6U)
#define MENU_COUNT   (5U)

static const char *const weights[WEIGHT_COUNT] =
{
    "1.0-1.5T", "1.5-2.0T", "2.0-2.5T", "2.5-3.0T", "3.0-3.5T", "3.5-4.0T"
};

static const char *const menu_items[MENU_COUNT] =
{
    "重量制动档", "制动等级", "工作状态", "等级默认", "返回首页"
};

static LcdUi_Page current_page = LCD_UI_HOME;
static uint8_t focus;
static uint8_t draft;
static bool confirm_default;

static bool ValidModel(const LcdUi_Model *model)
{
    return (model != NULL) && (model->level >= 1U) && (model->level <= 10U) &&
           (model->weight_index < WEIGHT_COUNT) && ((unsigned)model->status <= LCD_UI_UNCONFIGURED);
}

static void Header(const char *title)
{
    /* 页面保留边缘留白；完整物理像素映射另由串口测试图验证。 */
    Display_Text(6U, 3U, title, 1U, true);
    Display_Line(6U, 16U, 121U, 16U, true);
}

static void DrawLevel(uint8_t level, uint8_t x, uint8_t y, uint8_t scale)
{
    const char digits[] = {(level == 10U) ? '1' : (char)('0' + level), (level == 10U) ? '0' : '\0', '\0'};
    Display_Text(x, y, digits, scale, true);
}

static void Home(const LcdUi_Model *model)
{
    Header("制动档");
    Display_Text(66U, 5U, weights[model->weight_index], 1U, true);
    /* 等级为设定值；两字放大，避免原四字标签贴近两位数字。 */
    Display_Text(6U, 18U, "等级", 2U, true);
    /* 两位等级 10 也保留独立区域，不覆盖单位和条形图。 */
    DrawLevel(model->level, (model->level == 10U) ? 62U : 71U, 18U, 3U);
    Display_Text(103U, 29U, "/10", 1U, true);

    for (uint8_t index = 0U; index < 10U; ++index)
    {
        Display_Rect((uint8_t)(6U + index * 12U), 44U, 8U, 5U, index < model->level, true);
    }

    Display_Text(6U, 51U, (model->status == LCD_UI_BRAKING) ? "制动中" : "正常", 1U, true);
}

static void Menu(void)
{
    Header("设置菜单");

    const uint8_t first = (focus > 2U) ? (uint8_t)(focus - 2U) : 0U;

    for (uint8_t row = 0U; row < 3U; ++row)
    {
        const uint8_t item = (uint8_t)(first + row);
        const uint8_t y = (uint8_t)(18U + row * 15U);

        if (item == focus)
        {
            Display_Rect(6U, y, 116U, 13U, true, true);
        }

        Display_Text(8U, (uint8_t)(y + 1U), menu_items[item], 1U, item != focus);
    }
}

static void Fault(void)
{
    /* 双倍点阵强调状态与动作，不使用低对比度彩色背景。 */
    Display_Text(39U, 3U, "故障", 2U, true);
    Display_Line(6U, 30U, 121U, 30U, true);
    Display_Text(13U, 35U, "停车检查", 2U, true);
}

bool LcdUi_Render(const LcdUi_Model *model)
{
    if (!ValidModel(model))
    {
        return false;
    }

    Display_Clear(false);

    if (model->status == LCD_UI_FAULT)
    {
        Fault();
    }
    else if ((model->status == LCD_UI_UNCONFIGURED) && (current_page != LCD_UI_WEIGHT))
    {
        Header("未配置");
        Display_Text(26U, 20U, "重量档", 2U, true);
        Display_Text(38U, 49U, "确认设置", 1U, true);
    }
    else if ((model->status == LCD_UI_BRAKING) || (current_page == LCD_UI_HOME))
    {
        Home(model);
    }
    else if (current_page == LCD_UI_MENU)
    {
        Menu();
    }
    else if (current_page == LCD_UI_WEIGHT)
    {
        Header("重量制动档");
        Display_Text(17U, 24U, weights[draft], 2U, true);
        Display_Text(32U, 48U, "确认", 1U, true);
        Display_Text(80U, 48U, "返回", 1U, true);
    }
    else if (current_page == LCD_UI_LEVEL)
    {
        Header("制动等级");
        DrawLevel(model->level, (model->level == 10U) ? 38U : 50U, 22U, 4U);
        Display_Text(94U, 38U, "/10", 1U, true);
    }
    else if (current_page == LCD_UI_DIAGNOSTIC)
    {
        Header("工作状态");
        Display_Text(13U, 26U, "工作正常", 2U, true);
    }
    else
    {
        Header("等级默认");
        Display_Text(6U, 22U, "等级 5", 1U, true);
        Display_Rect(confirm_default ? 65U : 6U, 42U, 57U, 17U, true, true);
        Display_Text(14U, 44U, "取消", 1U, confirm_default);
        Display_Text(81U, 44U, "确认", 1U, !confirm_default);
    }

    return true;
}

static void OpenPage(LcdUi_Page page, const LcdUi_Model *model)
{
    if (!ValidModel(model) || ((unsigned)page > LCD_UI_DEFAULT) ||
        (model->status == LCD_UI_FAULT) ||
        ((model->status == LCD_UI_BRAKING) && (page != LCD_UI_HOME)))
    {
        return;
    }

    current_page = page;

    if (page == LCD_UI_MENU)
    {
        focus = 0U;
    }
    else if (page == LCD_UI_WEIGHT)
    {
        draft = model->weight_index;
    }
    else if (page == LCD_UI_DEFAULT)
    {
        confirm_default = false;
    }
}

void LcdUi_Reset(void)
{
    current_page = LCD_UI_HOME;
    focus = 0U;
    draft = 0U;
    confirm_default = false;
}

bool LcdUi_OnAction(LcdUi_Action action, const LcdUi_Model *model, LcdUi_Request *request)
{
    if (request == NULL)
    {
        return false;
    }

    request->type = LCD_UI_REQUEST_NONE;
    request->value = 0U;

    if (!ValidModel(model) || ((unsigned)action > LCD_UI_BACK) || (model->status == LCD_UI_FAULT))
    {
        return false;
    }

    if (model->status == LCD_UI_BRAKING)
    {
        /* 真实制动中参数生效策略尚待审批；台架不在制动状态修改模拟值。 */
        return false;
    }

    if ((model->status == LCD_UI_UNCONFIGURED) && (current_page != LCD_UI_WEIGHT))
    {
        if (action == LCD_UI_CONFIRM)
        {
            OpenPage(LCD_UI_WEIGHT, model);
            return true;
        }

        return false;
    }

    if (action == LCD_UI_BACK)
    {
        current_page = LCD_UI_HOME;
        return true;
    }

    if (action == LCD_UI_CONFIRM)
    {
        if (current_page == LCD_UI_HOME)
        {
            OpenPage(LCD_UI_MENU, model);
        }
        else if (current_page == LCD_UI_MENU)
        {
            const LcdUi_Page pages[] =
            {
                LCD_UI_WEIGHT, LCD_UI_LEVEL, LCD_UI_DIAGNOSTIC, LCD_UI_DEFAULT, LCD_UI_HOME
            };

            OpenPage(pages[focus], model);
        }
        else if (current_page == LCD_UI_WEIGHT)
        {
            request->type = LCD_UI_REQUEST_WEIGHT;
            request->value = draft;
            current_page = LCD_UI_HOME;
        }
        else if (current_page == LCD_UI_DEFAULT)
        {
            if (confirm_default)
            {
                request->type = LCD_UI_REQUEST_DEFAULT_LEVEL;
            }

            current_page = LCD_UI_HOME;
        }
        else
        {
            current_page = LCD_UI_MENU;
        }

        return true;
    }

    const bool increase = action == LCD_UI_PLUS;

    if ((current_page == LCD_UI_HOME) || (current_page == LCD_UI_LEVEL))
    {
        if (increase && (model->level < 10U))
        {
            request->type = LCD_UI_REQUEST_LEVEL;
            request->value = (uint8_t)(model->level + 1U);
        }
        else if (!increase && (model->level > 1U))
        {
            request->type = LCD_UI_REQUEST_LEVEL;
            request->value = (uint8_t)(model->level - 1U);
        }
    }
    else if (current_page == LCD_UI_MENU)
    {
        focus = increase ? (uint8_t)((focus + 1U) % MENU_COUNT) :
                           (uint8_t)((focus + MENU_COUNT - 1U) % MENU_COUNT);
    }
    else if (current_page == LCD_UI_WEIGHT)
    {
        if (increase && (draft < WEIGHT_COUNT - 1U))
        {
            ++draft;
        }
        else if (!increase && (draft > 0U))
        {
            --draft;
        }
    }
    else if (current_page == LCD_UI_DEFAULT)
    {
        confirm_default = increase;
    }
    else
    {
        return false;
    }

    return true;
}
