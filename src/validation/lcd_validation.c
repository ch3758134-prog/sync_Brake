/**
 * @file lcd_validation.c
 * @brief 串口模拟按键、状态和 LCD 边界测试；不连接真实制动或参数存储。
 */

#include "lcd_validation.h"

#include "board_cfg.h"
#include "display.h"
#include "lcd_ui.h"

#define TX_POLL_LIMIT (100000U)

static LcdUi_Model model = {5U, 2U, LCD_UI_READY};
static bool pattern_mode;
static bool first_frame = true;
static bool rx_error_reported;
static uint8_t active_backlight = BOARD_LCD_DEFAULT_BACKLIGHT;

void LcdValidation_Log(const char *text)
{
    while (*text != '\0')
    {
        Uart_Result result = UART_RESULT_BUSY;

        for (uint32_t poll = 0U; (poll < TX_POLL_LIMIT) && (result == UART_RESULT_BUSY); ++poll)
        {
            result = Uart_TryWriteByte(Board_UartConfig.instance, (uint8_t)*text);
        }

        if (result != UART_RESULT_OK)
        {
            return;
        }

        ++text;
    }
}

static void DrawPattern(void)
{
    Display_Clear(false);

    /* 外框验证 128×64 的实际边界；内框用于辨认四周缺失的像素。 */
    Display_Rect(0U, 0U, 128U, 64U, false, true);
    Display_Rect(4U, 4U, 120U, 56U, false, true);
    Display_Text(8U, 8U, "制动档", 1U, true);
    Display_Text(80U, 8U, "制动档", 1U, true);

    for (uint8_t row = 0U; row < 2U; ++row)
    {
        for (uint8_t col = 0U; col < 14U; ++col)
        {
            if (((row + col) % 2U) == 0U)
            {
                Display_Rect((uint8_t)(8U + col * 8U), (uint8_t)(24U + row * 8U), 8U, 8U, true, true);
            }
        }
    }

    /* 实心块与字形对照：区分液晶对比度不足与笔画过细。 */
    Display_Rect(8U, 44U, 22U, 12U, true, true);
    Display_Text(36U, 44U, "制动档", 1U, true);
    Display_Rect(98U, 44U, 22U, 12U, false, true);
    Display_Invalidate();
    pattern_mode = true;
}

static bool Render(void)
{
    pattern_mode = false;
    return LcdUi_Render(&model);
}

static void Help(void)
{
    LcdValidation_Log("+/- 增减或选项 e 确认 q 返回 h 首页\r\n");
    LcdValidation_Log("n 正常 v 制动 f 故障 u 未配置 t 显示测试 ? 帮助\r\n");
}

/* 台架候选色策略：正常/制动白，故障红，未配置黄；文字始终独立表达状态。 */
static bool UpdateBacklight(void)
{
    if (!Board_BacklightConfig.enabled)
    {
        return true;
    }

    const uint8_t color = (model.status == LCD_UI_FAULT) ? BACKLIGHT_RED :
                          (model.status == LCD_UI_UNCONFIGURED) ? (BACKLIGHT_RED | BACKLIGHT_GREEN) :
                          BOARD_LCD_DEFAULT_BACKLIGHT;

    if (color != active_backlight)
    {
        if (!Backlight_Set(color))
        {
            return false;
        }

        active_backlight = color;
    }

    return true;
}

/* 只有台架拥有模拟业务值；未来由真实参数模块校验并回执。 */
static bool ApplyRequest(const LcdUi_Request *request)
{
    switch (request->type)
    {
        case LCD_UI_REQUEST_NONE:
            break;
        case LCD_UI_REQUEST_LEVEL:
            model.level = request->value;
            break;
        case LCD_UI_REQUEST_WEIGHT:
            model.weight_index = request->value;

            if (model.status == LCD_UI_UNCONFIGURED)
            {
                model.status = LCD_UI_READY;
                return UpdateBacklight();
            }

            break;
        case LCD_UI_REQUEST_DEFAULT_LEVEL:
            model.level = 5U;
            break;
        default:
            return false;
    }

    return true;
}

static bool HandleCommand(uint8_t command)
{
    switch (command)
    {
        case '\r':
        case '\n':
            return true;
        case '?':
            Help();
            return true;
        case 't':
            DrawPattern();
            return true;
        case 'h':
            LcdUi_Reset();
            return Render();
        case 'n':
        case 'v':
        case 'f':
        case 'u':
            model.status = (command == 'n') ? LCD_UI_READY :
                           (command == 'v') ? LCD_UI_BRAKING :
                           (command == 'f') ? LCD_UI_FAULT : LCD_UI_UNCONFIGURED;
            LcdUi_Reset();
            return UpdateBacklight() && Render();
        case '+':
        case '-':
        case 'e':
        case 'q':
        {
            const LcdUi_Action action = (command == '+') ? LCD_UI_PLUS :
                                        (command == '-') ? LCD_UI_MINUS :
                                        (command == 'e') ? LCD_UI_CONFIRM : LCD_UI_BACK;
            LcdUi_Request request;

            if (pattern_mode)
            {
                LcdUi_Reset();
                return Render();
            }

            if (!LcdUi_OnAction(action, &model, &request))
            {
                LcdValidation_Log("[HMI] 操作不可用\r\n");
                return true;
            }

            return ApplyRequest(&request) && Render();
        }
        default:
            LcdValidation_Log("[UART] 未知指令，? 查看帮助\r\n");
            return true;
    }
}

bool LcdValidation_Init(void)
{
    LcdUi_Reset();
#if BOARD_LCD_HARDWARE_SPI
    LcdValidation_Log("[LCD] SPI2 1000kHz MODE0\r\n");
#else
    LcdValidation_Log("[LCD] GPIO SPI\r\n");
#endif
    char value[] = "EV=00 SEG=0 COM=0 OFFSET=0 LINE=00\r\n";
    value[3] = (char)('0' + Board_LcdConfig.contrast / 10U);
    value[4] = (char)('0' + Board_LcdConfig.contrast % 10U);
    value[10] = Board_LcdConfig.segment_reverse ? '1' : '0';
    value[16] = Board_LcdConfig.common_reverse ? '1' : '0';
    value[25] = (char)('0' + Board_LcdConfig.column_offset);
    value[32] = (char)('0' + Board_LcdConfig.start_line / 10U);
    value[33] = (char)('0' + Board_LcdConfig.start_line % 10U);
    LcdValidation_Log("[LCD 参数] ");
    LcdValidation_Log(value);
    return Render();
}

bool LcdValidation_Run(void)
{
    uint8_t command;
    const Uart_Result rx = Uart_TryReadByte(Board_UartConfig.instance, &command);

    if ((rx == UART_RESULT_OK) && !HandleCommand(command))
    {
        LcdValidation_Log("[LCD] 状态更新失败\r\n");
        return false;
    }

    if ((rx != UART_RESULT_OK) && (rx != UART_RESULT_BUSY))
    {
        if (!rx_error_reported)
        {
            LcdValidation_Log("[UART] 接收异常\r\n");
            rx_error_reported = true;
        }
    }
    else if (rx == UART_RESULT_OK)
    {
        rx_error_reported = false;
    }

    if (Display_HasPending() && !Display_FlushNext())
    {
        LcdValidation_Log("[LCD] TX ERROR\r\n");
        return false;
    }

    if (first_frame && !Display_HasPending())
    {
        first_frame = false;
        LcdValidation_Log("[LCD] TX OK\r\n");
    }

    return true;
}
