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
           (model->weight_index < WEIGHT_COUNT) && ((unsigned)model->status <= LCD_UI_BENCH);
}

static void Header(const char *title)
{
    Display_Text(6U, 1U, title, 1U, true);
    Display_Line(6U, 19U, 121U, 19U, true);
}

/* level 已由 ValidModel 限制为1～10；两位数字使用相同字格和间距。 */
static void DrawLevel(uint8_t level, uint8_t x, uint8_t y)
{
    if (level == 10U)
    {
        Display_Digit(x, y, 1U, true);
        Display_Digit((uint8_t)(x + 16U), y, 0U, true);
    }
    else
    {
        Display_Digit(x, y, level, true);
    }
}

static void Home(const LcdUi_Model *model)
{
    Header("制动档");
    Display_Text(72U, 6U, weights[model->weight_index], 1U, true);
    Display_Text(6U, 24U, "等级", 1U, true);
    DrawLevel(model->level, (model->level == 10U) ? 63U : 79U, 21U);
    Display_Text(103U, 31U, "/10", 1U, true);
    const char *label = (model->status == LCD_UI_BENCH) ? "TEST" :
                        (model->status == LCD_UI_BRAKING) ? "制动中" : "正常";
    Display_Text(6U, 47U, model->parameter_pending ? "保存中" : label, 1U, true);

    /* 底部左侧预留三字状态，右侧十格为用户设定等级而非实际制动力。 */
    for (uint8_t index = 0U; index < 10U; ++index)
    {
        Display_Rect((uint8_t)(62U + index * 6U), 52U, 5U, 8U, index < model->level, true);
    }
}

static void Menu(void)
{
    Header("设置菜单");

    /* 16 像素字格采用两行滚动窗口，保留全部五个菜单项。 */
    const uint8_t first = (focus > 0U) ? (uint8_t)(focus - 1U) : 0U;

    for (uint8_t row = 0U; row < 2U; ++row)
    {
        const uint8_t item = (uint8_t)(first + row);
        const uint8_t y = (uint8_t)(23U + row * 20U);

        if (item == focus)
        {
            Display_Rect(6U, y, 3U, 16U, true, true);
        }

        Display_Text(14U, y, menu_items[item], 1U, true);
    }
}

static void Fault(bool storage_fault)
{
    Display_Text(storage_fault ? 31U : 47U, 6U, storage_fault ? "保存故障" : "故障", 1U, true);
    Display_Line(6U, 30U, 121U, 30U, true);
    Display_Text(13U, 37U, "请停车后检查", 1U, true);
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
        Fault(model->storage_fault);
    }
    else if ((model->status == LCD_UI_UNCONFIGURED) && (current_page != LCD_UI_WEIGHT))
    {
        Header("未配置");
        Display_Text(96U, 6U, "TEST", 1U, true);
        Display_Text(22U, 24U, "设置重量档", 1U, true);
        Display_Text(47U, 46U, "确认", 1U, true);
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
        Display_Text(17U, 25U, weights[draft], 2U, true);
        Display_Text(10U, 46U, "确认", 1U, true);
        Display_Text(84U, 46U, "返回", 1U, true);
    }
    else if (current_page == LCD_UI_LEVEL)
    {
        Header("制动等级");
        DrawLevel(model->level, (model->level == 10U) ? 43U : 59U, 26U);
        Display_Text(94U, 36U, "/10", 1U, true);
    }
    else if (current_page == LCD_UI_DIAGNOSTIC)
    {
        Header("工作状态");
        if (model->status == LCD_UI_BENCH)
        {
            Display_Text(6U, 25U, "TEST  BRK/I/V NA", 1U, true);
            Display_Text(6U, 41U, "POWER OFF", 1U, true);
        }
        else
        {
            Display_Text(30U, 32U, "工作正常", 1U, true);
        }
    }
    else
    {
        Header("等级默认");
        Display_Text(14U, 24U, "等级", 1U, true);
        Display_Digit(65U, 21U, 5U, true);
        Display_Rect(confirm_default ? 65U : 6U, 44U, 57U, 18U, false, true);
        Display_Text(18U, 45U, "取消", 1U, true);
        Display_Text(77U, 45U, "确认", 1U, true);
    }

    if (model->parameter_pending && (model->status != LCD_UI_FAULT) && (current_page != LCD_UI_HOME))
    {
        Display_Text(108U, 6U, "...", 1U, true);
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
