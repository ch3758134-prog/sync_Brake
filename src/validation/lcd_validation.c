/**
 * @file lcd_validation.c
 * @brief 串口模拟按键、状态和 LCD 边界测试；不连接真实制动或参数存储。
 */

#include "lcd_validation.h"

#include "board_cfg.h"
#include "display.h"
#include "lcd_ui.h"
#include "timebase.h"
#include "validation_log.h"

static LcdUi_Model model = {5U, 2U, LCD_UI_READY};
static bool pattern_mode;
static bool first_frame = true;
static bool rx_error_reported;
static bool acceleration_page = true;
static bool acceleration_refresh = true;
static uint32_t last_acceleration_ms;
static Acceleration_Quality last_quality;

static void DrawPattern(void)
{
    acceleration_page = false;
    Display_Clear(false);

    /* 外框验证 128×64 的实际边界；内框用于辨认四周缺失的像素。 */
    Display_Rect(0U, 0U, 128U, 64U, false, true);
    Display_Rect(4U, 4U, 120U, 56U, false, true);
    /* 16×16 中文与独立数字字模，保持原边界及实心块测试。 */
    Display_Text(8U, 8U, "等级", 1U, true);
    Display_Digit(65U, 6U, 0U, true);
    Display_Digit(81U, 6U, 5U, true);
    Display_Digit(97U, 6U, 9U, true);

    for (uint8_t row = 0U; row < 2U; ++row)
    {
        for (uint8_t col = 0U; col < 18U; ++col)
        {
            if (((row + col) % 2U) == 0U)
            {
                Display_Rect((uint8_t)(8U + col * 6U), (uint8_t)(31U + row * 6U), 6U, 6U, true, true);
            }
        }
    }

    /* 实心块与字形对照：区分液晶对比度不足与笔画过细。 */
    Display_Rect(8U, 44U, 22U, 12U, true, true);
    Display_Text(36U, 43U, "制动档", 1U, true);
    Display_Rect(98U, 44U, 22U, 12U, false, true);
    Display_Invalidate();
    pattern_mode = true;
}

static bool Render(void)
{
    pattern_mode = false;
    acceleration_page = false;
    return LcdUi_Render(&model);
}

static void Help(void)
{
    Validation_Log("a 加速度 h 首页 +/- 增减或选项 e 确认 q 返回\r\n");
    Validation_Log("n 正常 v 制动 f 故障 u 未配置 t 显示测试 ? 帮助\r\n");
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
        case 'a':
            acceleration_page = true;
            acceleration_refresh = true;
            pattern_mode = false;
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
            return Render();
        case '+':
        case '-':
        case 'e':
        case 'q':
        {
            const LcdUi_Action action = (command == '+') ? LCD_UI_PLUS :
                                        (command == '-') ? LCD_UI_MINUS :
                                        (command == 'e') ? LCD_UI_CONFIRM : LCD_UI_BACK;
            LcdUi_Request request;

            if (pattern_mode || acceleration_page)
            {
                LcdUi_Reset();
                return Render();
            }

            if (!LcdUi_OnAction(action, &model, &request))
            {
                Validation_Log("[HMI] 操作不可用\r\n");
                return true;
            }

            return ApplyRequest(&request) && Render();
        }
        default:
            Validation_Log("[UART] 未知指令，? 查看帮助\r\n");
            return true;
    }
}

bool LcdValidation_Init(void)
{
    LcdUi_Reset();
#if BOARD_LCD_HARDWARE_SPI
    Validation_Log("[LCD] SPI2 1000kHz MODE0\r\n");
#else
    Validation_Log("[LCD] GPIO SPI\r\n");
#endif
    char value[] = "EV=00 SEG=0 COM=0 OFFSET=0 LINE=00\r\n";
    value[3] = (char)('0' + Board_LcdConfig.contrast / 10U);
    value[4] = (char)('0' + Board_LcdConfig.contrast % 10U);
    value[10] = Board_LcdConfig.segment_reverse ? '1' : '0';
    value[16] = Board_LcdConfig.common_reverse ? '1' : '0';
    value[25] = (char)('0' + Board_LcdConfig.column_offset);
    value[32] = (char)('0' + Board_LcdConfig.start_line / 10U);
    value[33] = (char)('0' + Board_LcdConfig.start_line % 10U);
    Validation_Log("[LCD 参数] ");
    Validation_Log(value);
    char analog[] = "[LCD] BIAS=1/9 RR=0\r\n";
    analog[13] = Board_LcdConfig.bias_1_7 ? '7' : '9';
    analog[18] = (char)('0' + Board_LcdConfig.resistor_ratio_code);
    Validation_Log(analog);
    acceleration_page = true;
    acceleration_refresh = true;
    return true;
}

/* 只用已验证的 ASCII 字形，三行数值为滤波后的传感器坐标系 mg。 */
static void DrawAcceleration(const Acceleration_State *acceleration)
{
    const char *status = "ACC WAIT";

    switch (acceleration->quality)
    {
        case ACCELERATION_VALID:
            status = acceleration->stable ? "ACC STABLE" : "ACC UNSTABLE";
            break;
        case ACCELERATION_STALE:
            status = "ACC STALE";
            break;
        case ACCELERATION_FAULT:
            status = "ACC FAULT";
            break;
        case ACCELERATION_LIMIT:
            status = "ACC LIMIT";
            break;
        default:
            break;
    }

    Display_Clear(false);
    Display_Text(4U, 1U, status, 1U, true);
    Display_Text(110U, 1U, "MG", 1U, true);
    Display_Line(4U, 10U, 123U, 10U, true);

    for (uint8_t axis = 0U; axis < 3U; ++axis)
    {
        char line[] = "X:------";
        line[0] = "XYZ"[axis];

        if (acceleration->quality == ACCELERATION_VALID)
        {
            const int32_t value = acceleration->filtered_mg[axis];
            uint32_t magnitude = (uint32_t)((value < 0) ? -value : value);
            line[2] = (value < 0) ? '-' : '+';

            for (uint8_t digit = 0U; digit < 5U; ++digit)
            {
                line[7U - digit] = (char)('0' + magnitude % 10U);
                magnitude /= 10U;
            }
        }

        Display_Text(6U, (uint8_t)(13U + 16U * axis), line, 2U, true);
    }
}

bool LcdValidation_Run(const Acceleration_State *acceleration)
{
    uint8_t command;
    const Uart_Result rx = Uart_TryReadByte(Board_UartConfig.instance, &command);

    if ((rx == UART_RESULT_OK) && !HandleCommand(command))
    {
        Validation_Log("[LCD] 状态更新失败\r\n");
        return false;
    }

    if ((rx != UART_RESULT_OK) && (rx != UART_RESULT_BUSY))
    {
        if (!rx_error_reported)
        {
            Validation_Log("[UART] 接收异常\r\n");
            rx_error_reported = true;
        }
    }
    else if (rx == UART_RESULT_OK)
    {
        rx_error_reported = false;
    }

    if (acceleration_page &&
        (acceleration_refresh || (last_quality != acceleration->quality) ||
         (!Display_HasPending() && Timebase_Elapsed(last_acceleration_ms, 200U))))
    {
        DrawAcceleration(acceleration);
        acceleration_refresh = false;
        last_quality = acceleration->quality;
        last_acceleration_ms = Timebase_NowMs();
    }

    if (Display_HasPending() && !Display_FlushNext())
    {
        Validation_Log("[LCD] TX ERROR\r\n");
        return false;
    }

    if (first_frame && !Display_HasPending())
    {
        first_frame = false;
        Validation_Log("[LCD] TX OK\r\n");
    }

    return true;
}
