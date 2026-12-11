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
    LCD_UI_UNCONFIGURED,
    LCD_UI_BENCH  /* 参数有效，但仅隔离台架，不表示车辆制动就绪。 */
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

/* HMI 只消费外部业务快照，不拥有参数或运行状态。 */
typedef struct
{
    uint8_t level;
    uint8_t weight_index;
    LcdUi_Status status;
    bool parameter_pending;
    bool storage_fault;
} LcdUi_Model;

/** @brief 建立或替换绘图快照；不传输LCD。 */
bool LcdUi_BeginRender(const LcdUi_Model *model);
bool LcdUi_RenderPending(void);
/** @brief 每次最多绘制一个布局分片；完成前不得刷新帧缓冲。 */
void LcdUi_RenderNext(void);

/** @brief 同步完成绘图，仅供Host对照；运行时使用分片接口。 */
bool LcdUi_Render(const LcdUi_Model *model);

typedef enum
{
    LCD_UI_REQUEST_NONE,
    LCD_UI_REQUEST_LEVEL,
    LCD_UI_REQUEST_WEIGHT,
    LCD_UI_REQUEST_DEFAULT_LEVEL
} LcdUi_RequestType;

typedef struct
{
    LcdUi_RequestType type;
    uint8_t value;
} LcdUi_Request;

/** @brief 返回首页并清除导航草稿；业务状态变更时由集成方调用。 */
void LcdUi_Reset(void);

/**
 * @brief 处理导航或生成参数请求，不修改业务模型；成功不代表参数已生效。
 * @note 主循环调用；请求由外部业务或隔离台架处理，拒绝时不提交请求。
 */
bool LcdUi_OnAction(LcdUi_Action action, const LcdUi_Model *model, LcdUi_Request *request);

#endif /* ASW_HMI_LCD_UI_H */
