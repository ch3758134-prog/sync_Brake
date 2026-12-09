/**
 * @file main.c
 * @brief EVB LCD 点屏及串口模拟产品交互；不启用任何制动功率。
 */

#include "board_cfg.h"
#include "display.h"
#include "lcd_ui.h"
#include "timebase.h"
#include "timer.h"

#define STARTUP_PATTERN_MS (1500U)
#define TX_POLL_LIMIT      (100000U)

static LcdUi_Model model = {5U, 2U, LCD_UI_READY};
static bool backlight_ready;
static bool segment_reverse;
static bool common_reverse;
static uint8_t column_offset;
static uint8_t contrast;
static bool splash;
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
    Display_Rect(0U, 0U, 128U, 64U, false, true);
    Display_Text(4U, 4U, "LCD 128X64", 1U, true);
    Display_Text(4U, 16U, "TL", 1U, true);
    Display_Text(108U, 16U, "TR", 1U, true);

    for (uint8_t row = 0U; row < 4U; ++row)
    {
        for (uint8_t col = 0U; col < 16U; ++col)
        {
            if (((row + col) % 2U) == 0U)
            {
                Display_Rect((uint8_t)(col * 8U), (uint8_t)(23U + row * 8U), 8U, 8U, true, true);
            }
        }
    }

    Display_Text(4U, 55U, "BL", 1U, true);
    Display_Text(108U, 55U, "BR", 1U, true);
    Display_Invalidate();
    pattern_mode = true;
}

static void RenderUi(void)
{
    if (!LcdUi_Render(&model))
    {
        Log("ERR MODEL\r\n");
        return;
    }

    pattern_mode = false;
}

static void Help(void)
{
    Log("LCD DEMO 115200 8N1; SEND ONE ASCII BYTE\r\n");
    Log("h home m menu w weight d diagnostic + - e OK q back\r\n");
    Log("n ready v braking f fault u unconfigured; t pattern k clear a all\r\n");
    Log("c lower C higher contrast; x SEG y COM o offset\r\n");
    Log("r red g green b blue 0 off (EVB backlight)\r\n");
}

static void LogSettings(void)
{
    char value[] = "EV=00 SEG=0 COM=0 OFFSET=0\r\n";
    value[3] = (char)('0' + contrast / 10U);
    value[4] = (char)('0' + contrast % 10U);
    value[10] = segment_reverse ? '1' : '0';
    value[16] = common_reverse ? '1' : '0';
    value[25] = (char)('0' + column_offset);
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

    if ((command == 'c') || (command == 'C') || (command == 'x') || (command == 'y') || (command == 'o'))
    {
        if (!AdjustPanel(command))
        {
            Log("ERR LCD COMMAND\r\n");
            Stop();
        }

        return;
    }

    if ((command == 'r') || (command == 'g') || (command == 'b') || (command == '0'))
    {
        const uint8_t mask = (command == 'r') ? BACKLIGHT_RED :
                             (command == 'g') ? BACKLIGHT_GREEN :
                             (command == 'b') ? BACKLIGHT_BLUE : 0U;

        Log((backlight_ready && Backlight_Set(mask)) ? "BACKLIGHT REQUEST SENT\r\n" :
                                                     "BACKLIGHT DISABLED OR ERROR\r\n");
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
            Log("REJECTED BY DEMO STATUS\r\n");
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
            Log("REJECTED BY DEMO STATUS\r\n");
            return;
        }

        RenderUi();
    }
    else
    {
        Log("UNKNOWN; SEND ?\r\n");
        return;
    }

    splash = false;
    Log("DEMO COMMAND ACCEPTED\r\n");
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

    Log("\r\nLCD BOOT\r\n");

    if (!Timer_Init(BOARD_TIMER_PRIORITY) ||
        !Timer_Configure(BOARD_LED_TIMER_CHANNEL, 500000U, TimerCallback) ||
        !Timer_Start(BOARD_LED_TIMER_CHANNEL) ||
        !Timebase_Init(BOARD_TIMEBASE_CHANNEL))
    {
        Log("ERR TIMEBASE/TIMER\r\n");
        Stop();
    }

    /* 先点亮背光，再初始化 LCD；初始只请求绿色，不自动点亮三色。 */
    backlight_ready = Backlight_Init(&Board_BacklightConfig);

    if (Board_BacklightConfig.enabled)
    {
        if (!backlight_ready || !Backlight_Set(BACKLIGHT_GREEN))
        {
            Log("ERR BACKLIGHT INIT\r\n");
            Stop();
        }

        Log("BACKLIGHT GREEN REQUEST SENT\r\n");
    }
    else
    {
        Log("BACKLIGHT DISABLED; LEAVE WIRES OPEN\r\n");
    }

    if (!St7565r_Init(&Board_LcdConfig))
    {
        Log("ERR LCD INIT\r\n");
        Stop();
    }

    Log("LCD INIT COMMANDS SENT (WRITE ONLY)\r\n");

    segment_reverse = Board_LcdConfig.segment_reverse;
    common_reverse = Board_LcdConfig.common_reverse;
    column_offset = Board_LcdConfig.column_offset;
    contrast = Board_LcdConfig.contrast;
    LogSettings();
    Help();

    DrawPattern();
    splash = true;
    const uint32_t started_ms = Timebase_NowMs();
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
            Log("UART RX ERROR; SEND AGAIN\r\n");
        }

        if (splash && Timebase_Elapsed(started_ms, STARTUP_PATTERN_MS))
        {
            splash = false;
            RenderUi();
        }

        if (Display_HasPending())
        {
            pending = true;

            if (!Display_FlushNext())
            {
                Log("ERR LCD PAGE\r\n");
                Stop();
            }
        }
        else if (pending)
        {
            pending = false;
            Log("LCD FRAME SENT\r\n");
        }
    }
}
