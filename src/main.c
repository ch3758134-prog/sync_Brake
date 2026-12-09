/**
 * @file main.c
 * @brief EVB LCD 点屏及串口模拟产品交互；不启用任何制动功率。
 */

#include "board_cfg.h"
#include "display.h"
#include "lcd_ui.h"
#include "timebase.h"
#include "timer.h"

#define TX_POLL_LIMIT      (100000U)

static LcdUi_Model model = {5U, 2U, LCD_UI_READY};
static bool backlight_ready;
static bool segment_reverse;
static bool common_reverse;
static uint8_t column_offset;
static uint8_t start_line;
static uint8_t contrast;
static bool pattern_mode;

static void Log(const char *text)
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

static void Stop(void)
{
    if (backlight_ready)
    {
        (void)Backlight_Set(0U);
    }

    /* EVB 观察灯，失败时尽力点亮红灯；不是制动关断逻辑。 */
    (void)Gpio_Write(BOARD_LED_RED, false);

    for (;;)
    {
    }
}

static void TimerCallback(void)
{
    /* 独立定时中断观察，不影响 LCD 页传输。 */
    (void)Gpio_Toggle(BOARD_LED_BLUE);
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

    Display_Text(8U, 44U, "BL", 1U, true);
    Display_Text(108U, 44U, "BR", 1U, true);
    Display_Invalidate();
    pattern_mode = true;
}

static void RenderUi(void)
{
    if (!LcdUi_Render(&model))
    {
        Log("[错误] LCD 模拟数据无效\r\n");
        return;
    }

    pattern_mode = false;
}

static void Help(void)
{
    Log("[操作] LCD 台架测试，115200 8N1，每次发送一个字符\r\n");
    Log("h 首页 / m 菜单 / w 重量档 / d 诊断\r\n");
    Log("+ 增加 / - 减小 / e 确认 / q 返回\r\n");
    Log("n 正常 / v 制动中 / f 故障 / u 未配置\r\n");
    Log("t 全屏边界及字形测试 / k 清屏 / a 全点显示\r\n");
    Log("c 降低对比度 / C 提高对比度 / x SEG / y COM / o 列偏移\r\n");
    Log("l 起始行减1 / L 起始行加1 / z 起始行切换半屏\r\n");
    Log("r 红色 / g 绿色 / b 蓝色 / 0 关闭背光\r\n");
    Log("j 黄 / i 青 / p 紫 / s 白（需板级允许同时点亮）\r\n");
    Log("? 查看帮助\r\n");
}

static void LogSettings(void)
{
    char value[] = "EV=00 SEG=0 COM=0 OFFSET=0 LINE=00\r\n";
    value[3] = (char)('0' + contrast / 10U);
    value[4] = (char)('0' + contrast % 10U);
    value[10] = segment_reverse ? '1' : '0';
    value[16] = common_reverse ? '1' : '0';
    value[25] = (char)('0' + column_offset);
    value[32] = (char)('0' + start_line / 10U);
    value[33] = (char)('0' + start_line % 10U);
    Log("[LCD 参数] ");
    Log(value);
}

static bool AdjustPanel(uint8_t command)
{
    if ((command == 'c') || (command == 'C'))
    {
        uint8_t next = contrast;

        if ((command == 'C') && (next < ST7565R_MAX_CONTRAST))
        {
            ++next;
        }
        else if ((command == 'c') && (next > 0U))
        {
            --next;
        }

        if (!St7565r_SetContrast(next))
        {
            return false;
        }

        contrast = next;
    }
    else if ((command == 'l') || (command == 'L') || (command == 'z'))
    {
        const uint8_t next = (command == 'z') ? (uint8_t)(start_line ^ 32U) :
                             (command == 'L') ? (uint8_t)((start_line + 1U) % 64U) :
                                                (uint8_t)((start_line + 63U) % 64U);

        if (!St7565r_SetStartLine(next))
        {
            return false;
        }

        start_line = next;
    }
    else
    {
        const bool seg = (command == 'x') ? !segment_reverse : segment_reverse;
        const bool com = (command == 'y') ? !common_reverse : common_reverse;
        const uint8_t offset = (command == 'o') ? (uint8_t)((column_offset + 1U) % 5U) : column_offset;

        if (!St7565r_SetOrientation(seg, com, offset))
        {
            return false;
        }

        segment_reverse = seg;
        common_reverse = com;
        column_offset = offset;
        Display_Invalidate();
    }

    LogSettings();

    return true;
}

static void HandleCommand(uint8_t command)
{
    if ((command == '\r') || (command == '\n'))
    {
        return;
    }

    if (command == '?')
    {
        Help();
        return;
    }

    if ((command == 'c') || (command == 'C') || (command == 'x') || (command == 'y') ||
        (command == 'o') || (command == 'l') || (command == 'L') || (command == 'z'))
    {
        if (!AdjustPanel(command))
        {
            Log("[错误] LCD 控制命令发送失败\r\n");
            Stop();
        }

        return;
    }

    if ((command == 'r') || (command == 'g') || (command == 'b') || (command == '0') ||
        (command == 'j') || (command == 'i') || (command == 'p') || (command == 's'))
    {
        const uint8_t mask = (command == 'r') ? BACKLIGHT_RED :
                             (command == 'g') ? BACKLIGHT_GREEN :
                             (command == 'b') ? BACKLIGHT_BLUE :
                             (command == 'j') ? (BACKLIGHT_RED | BACKLIGHT_GREEN) :
                             (command == 'i') ? (BACKLIGHT_GREEN | BACKLIGHT_BLUE) :
                             (command == 'p') ? (BACKLIGHT_RED | BACKLIGHT_BLUE) :
                             (command == 's') ? (BACKLIGHT_RED | BACKLIGHT_GREEN | BACKLIGHT_BLUE) : 0U;
        const uint8_t channels = (command == 's') ? 3U :
                                 ((command == 'j') || (command == 'i') || (command == 'p')) ? 2U :
                                 (command == '0') ? 0U : 1U;

        if (channels > Board_BacklightConfig.max_active_channels)
        {
            Log("[拒绝] 混色需要多路同时输出，板级电流限制未解除，保持原背光\r\n");
            Log("[提示] 白色需 RGB 三路；请先用 r/g/b 分别验证并测量背光电流\r\n");
            return;
        }

        if (backlight_ready && Backlight_Set(mask))
        {
            const char *color = (command == 'r') ? "红色" :
                                (command == 'g') ? "绿色" :
                                (command == 'b') ? "蓝色" :
                                (command == 'j') ? "黄色候选" :
                                (command == 'i') ? "青色候选" :
                                (command == 'p') ? "紫色候选" :
                                (command == 's') ? "白色候选" : "关闭";

            Log("[背光] 控制信号已输出：");
            Log(color);
            Log("（未确认实物状态）\r\n");
        }
        else
        {
            Log("[错误] 背光未启用或控制输出失败\r\n");
        }

        return;
    }

    if (command == 't')
    {
        DrawPattern();
    }
    else if ((command == 'k') || (command == 'a'))
    {
        Display_Clear(command == 'a');
        Display_Invalidate();
        pattern_mode = true;
    }
    else if ((command == 'h') || (command == 'm') || (command == 'w') || (command == 'd'))
    {
        if (((command != 'h') && ((model.status == LCD_UI_BRAKING) || (model.status == LCD_UI_FAULT))) ||
            ((model.status == LCD_UI_UNCONFIGURED) && (command != 'h') && (command != 'w')))
        {
            Log("[拒绝] 当前模拟状态不允许此操作\r\n");
            return;
        }

        const LcdUi_Page page = (command == 'h') ? LCD_UI_HOME :
                                (command == 'm') ? LCD_UI_MENU :
                                (command == 'w') ? LCD_UI_WEIGHT : LCD_UI_DIAGNOSTIC;
        LcdUi_Open(page, &model);
        RenderUi();
    }
    else if ((command == 'n') || (command == 'v') || (command == 'f') || (command == 'u'))
    {
        model.status = (command == 'n') ? LCD_UI_READY :
                       (command == 'v') ? LCD_UI_BRAKING :
                       (command == 'f') ? LCD_UI_FAULT : LCD_UI_UNCONFIGURED;
        LcdUi_Open(LCD_UI_HOME, &model);
        RenderUi();
    }
    else if ((command == '+') || (command == '-') || (command == 'e') || (command == 'q'))
    {
        const LcdUi_Action action = (command == '+') ? LCD_UI_PLUS :
                                    (command == '-') ? LCD_UI_MINUS :
                                    (command == 'e') ? LCD_UI_CONFIRM : LCD_UI_BACK;

        if (pattern_mode)
        {
            LcdUi_Open(LCD_UI_HOME, &model);
        }

        if (!LcdUi_OnAction(action, &model))
        {
            Log("[拒绝] 当前模拟状态不允许此操作\r\n");
            return;
        }

        RenderUi();
    }
    else
    {
        Log("[提示] 未知指令，发送 ? 查看帮助\r\n");
        return;
    }

    Log("[操作] 台架指令已接受\r\n");
}

int main(void)
{
    if (!Clock_Init(&Board_ClockConfig) || !Gpio_Init(Board_GpioConfig, BOARD_GPIO_COUNT))
    {
        Stop();
    }

    if (!Uart_Init(&Board_UartConfig))
    {
        Stop();
    }

    Log("\r\n[启动] LCD 台架测试\r\n");

    if (!Timer_Init(BOARD_TIMER_PRIORITY) ||
        !Timer_Configure(BOARD_LED_TIMER_CHANNEL, 500000U, TimerCallback) ||
        !Timer_Start(BOARD_LED_TIMER_CHANNEL) ||
        !Timebase_Init(BOARD_TIMEBASE_CHANNEL))
    {
        Log("[错误] 定时器或系统时基初始化失败\r\n");
        Stop();
    }

    /* 先点亮经实测确认的白色背光，再初始化 LCD。 */
    backlight_ready = Backlight_Init(&Board_BacklightConfig);

    if (Board_BacklightConfig.enabled)
    {
        if (!backlight_ready || !Backlight_Set(BOARD_LCD_DEFAULT_BACKLIGHT))
        {
            Log("[错误] 背光初始化或控制输出失败\r\n");
            Stop();
        }

        Log("[背光] 已输出白色背光控制信号（未确认实物点亮）\r\n");
    }
    else
    {
        Log("[背光] 未启用，请勿连接控制线\r\n");
    }

#if BOARD_LCD_HARDWARE_SPI
    Log("[LCD 总线] SPI2 硬件 SPI，1 MHz，MODE0，J18-12 SCK / J18-13 SOUT\r\n");
#else
    Log("[LCD 总线] GPIO SPI，J17-11 SCL / J17-12 SDA\r\n");
#endif

    if (!St7565r_Init(&Board_LcdConfig))
    {
        Log("[错误] LCD 初始化命令发送失败\r\n");
        Stop();
    }

    Log("[LCD] 初始化命令已发送（只写接口，无回读）\r\n");

    segment_reverse = Board_LcdConfig.segment_reverse;
    common_reverse = Board_LcdConfig.common_reverse;
    column_offset = Board_LcdConfig.column_offset;
    start_line = Board_LcdConfig.start_line;
    contrast = Board_LcdConfig.contrast;
    LogSettings();
    Help();

    /* 默认直接显示产品页面，测试图仅在串口显式请求时出现。 */
    RenderUi();
    bool pending = true;
    (void)Gpio_Write(BOARD_LED_GREEN, false);

    for (;;)
    {
        uint8_t command;
        const Uart_Result rx = Uart_TryReadByte(Board_UartConfig.instance, &command);

        if (rx == UART_RESULT_OK)
        {
            HandleCommand(command);
        }
        else if (rx != UART_RESULT_BUSY)
        {
            Log("[错误] 串口接收异常，请重新发送\r\n");
        }

        if (Display_HasPending())
        {
            pending = true;

            if (!Display_FlushNext())
            {
                Log("[错误] LCD 页面数据发送失败\r\n");
                Stop();
            }
        }
        else if (pending)
        {
            pending = false;
            Log("[LCD] 显示缓冲数据已发送（未确认实物显示）\r\n");
        }
    }
}
