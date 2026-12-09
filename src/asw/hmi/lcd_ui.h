/**
 * @file lcd_ui.h
 * @brief LCD 产品页面及逻辑交互，不依赖 UART、按键或真实制动控制。
 */
#ifndef ASW_HMI_LCD_UI_H
#define ASW_HMI_LCD_UI_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    LCD_UI_READY,
    LCD_UI_BRAKING,
    LCD_UI_FAULT,
    LCD_UI_UNCONFIGURED
} LcdUi_Status;

typedef enum
{
    LCD_UI_HOME,
    LCD_UI_MENU,
    LCD_UI_WEIGHT,
    LCD_UI_LEVEL,
    LCD_UI_DIAGNOSTIC,
    LCD_UI_DEFAULT
} LcdUi_Page;

typedef enum
{
    LCD_UI_MINUS,
    LCD_UI_PLUS,
    LCD_UI_CONFIRM,
    LCD_UI_BACK
} LcdUi_Action;

/* 当前仅由 EVB 模拟模型供数；未来由统一参数/状态合同接入。 */
typedef struct
{
    uint8_t level;
    uint8_t weight_index;
    LcdUi_Status status;
} LcdUi_Model;

/** @brief 显示固定模型；非法数据拒绝，故障状态优先于其他页面。 */
bool LcdUi_Render(const LcdUi_Model *model);

/** @brief 选择页面，编辑重量档时复制当前档位为草稿。 */
void LcdUi_Open(LcdUi_Page page, const LcdUi_Model *model);

/**
 * @brief EVB 模拟交互，接受/拒绝仅针对模拟模型；没有制动、Flash 或蓝牙调用。
 * @note 主循环唯一调用方；后续真实参数接入时替换模拟模型修改为请求/回执。
 */
bool LcdUi_OnAction(LcdUi_Action action, LcdUi_Model *model);

#endif /* ASW_HMI_LCD_UI_H */
