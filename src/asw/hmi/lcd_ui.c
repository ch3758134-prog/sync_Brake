/**
 * @file lcd_ui.c
 * @brief 128×64 产品页面布局及隔离台架模拟参数交互。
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
    "重量制动档", "制动力等级", "工作状态", "恢复默认", "返回首页"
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
    Display_Text(2U, 1U, title, 1U, true);
    Display_Text(102U, 3U, "DEMO", 1U, true);
    Display_Line(0U, 14U, 127U, 14U, true);
}

static void DrawLevel(uint8_t level, uint8_t x, uint8_t y, uint8_t scale)
{
    const char digits[] = {(level == 10U) ? '1' : (char)('0' + level), (level == 10U) ? '0' : '\0', '\0'};
    Display_Text(x, y, digits, scale, true);
}

static void Home(const LcdUi_Model *model)
{
    Header("制动档");
    Display_Text(48U, 3U, weights[model->weight_index], 1U, true);
    Display_Text(4U, 21U, "制动力", 1U, true);
    DrawLevel(model->level, 67U, 17U, 3U);
    Display_Text(106U, 30U, "/10", 1U, true);

    for (uint8_t index = 0U; index < 10U; ++index)
    {
        Display_Rect((uint8_t)(4U + index * 12U), 42U, 10U, 7U, index < model->level, true);
    }

    Display_Text(4U, 51U, (model->status == LCD_UI_BRAKING) ? "制动中" : "工作正常", 1U, true);
    Display_Text(104U, 55U, "MENU", 1U, true);
}

static void Menu(void)
{
    Header("设置菜单");

    const uint8_t first = (focus > 2U) ? (uint8_t)(focus - 2U) : 0U;

    for (uint8_t row = 0U; row < 3U; ++row)
    {
        const uint8_t item = (uint8_t)(first + row);
        const uint8_t y = (uint8_t)(17U + row * 15U);

        if (item == focus)
        {
            Display_Rect(0U, y, 128U, 14U, true, true);
        }

        Display_Text(4U, (uint8_t)(y + 1U), menu_items[item], 1U, item != focus);
    }
}

static void Fault(void)
{
    Header("故障");
    Display_Text(4U, 18U, "输出回路异常", 1U, true);
    Display_Text(4U, 34U, "请停车后检查", 1U, true);
    Display_Text(4U, 52U, "DEMO E01", 1U, true);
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
        Display_Text(4U, 20U, "选择重量档", 1U, true);
        Display_Text(4U, 40U, "W / OK", 1U, true);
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
        Display_Text(12U, 21U, weights[draft], 2U, true);
        Display_Text(4U, 50U, "- +", 1U, true);
        Display_Text(32U, 48U, "确认", 1U, true);
        Display_Text(80U, 48U, "返回", 1U, true);
    }
    else if (current_page == LCD_UI_LEVEL)
    {
        Header("制动力等级");
        DrawLevel(model->level, 43U, 21U, 4U);
        Display_Text(88U, 38U, "/10", 1U, true);
        Display_Text(4U, 54U, "- +   OK", 1U, true);
    }
    else if (current_page == LCD_UI_DIAGNOSTIC)
    {
        Header("工作状态");
        Display_Text(4U, 20U, "工作正常", 1U, true);
        Display_Text(4U, 36U, "DEMO", 1U, true);
        Display_Text(4U, 53U, "OK / BACK", 1U, true);
    }
    else
    {
        Header("恢复默认");
        Display_Text(4U, 20U, "制动力 5", 1U, true);
        Display_Rect(confirm_default ? 65U : 2U, 42U, 60U, 17U, true, true);
        Display_Text(14U, 44U, "取消", 1U, confirm_default);
        Display_Text(81U, 44U, "确认", 1U, !confirm_default);
    }

    return true;
}

void LcdUi_Open(LcdUi_Page page, const LcdUi_Model *model)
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

bool LcdUi_OnAction(LcdUi_Action action, LcdUi_Model *model)
{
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
            LcdUi_Open(LCD_UI_WEIGHT, model);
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
            LcdUi_Open(LCD_UI_MENU, model);
        }
        else if (current_page == LCD_UI_MENU)
        {
            const LcdUi_Page pages[] =
            {
                LCD_UI_WEIGHT, LCD_UI_LEVEL, LCD_UI_DIAGNOSTIC, LCD_UI_DEFAULT, LCD_UI_HOME
            };

            LcdUi_Open(pages[focus], model);
        }
        else if (current_page == LCD_UI_WEIGHT)
        {
            model->weight_index = draft;
            model->status = LCD_UI_READY;
            current_page = LCD_UI_HOME;
        }
        else if (current_page == LCD_UI_DEFAULT)
        {
            if (confirm_default)
            {
                model->level = 5U;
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
            ++model->level;
        }
        else if (!increase && (model->level > 1U))
        {
            --model->level;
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
