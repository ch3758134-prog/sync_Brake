/**
 * @file main.c
 * @brief EVB 基础驱动使用示例：定时器、时间基准及 OSIF 延时。
 * @note 仅用于隔离制动功率的评估板。
 */

#include "board.h"
#include "board_cfg.h"
#include "gpio.h"
#include "osif.h"
#include "timebase.h"
#include "timer.h"

/* CH1 每 500 ms 产生一次中断，在回调中翻转蓝灯。 */
static void TimerCallback(void)
{
    (void)Gpio_Toggle(BOARD_LED_BLUE);
}

int main(void)
{
    /* 初始化板级时钟、GPIO、中断、定时器及 CH0 时间基准。 */
    if (Board_Init() != BOARD_INIT_OK)
    {
        for (;;)
        {
            /* 初始化失败，停止运行。 */
        }
    }

    /* Timer 周期单位为 us，500000 us = 500 ms。 */
    if (!Timer_Configure(BOARD_LED_TIMER_CHANNEL, 500000U, TimerCallback))
    {
        for (;;)
        {
            /* 定时器配置失败。 */
        }
    }

    if (!Timer_Start(BOARD_LED_TIMER_CHANNEL))
    {
        for (;;)
        {
            /* 定时器启动失败。 */
        }
    }

    uint32_t green_last_ms = Timebase_NowMs();

    for (;;)
    {
        /* 主循环使用 Timebase，每 1000 ms 翻转绿灯。 */
        if (Timebase_Elapsed(green_last_ms, 1000U))
        {
            green_last_ms = Timebase_NowMs();
            (void)Gpio_Toggle(BOARD_LED_GREEN);
        }

        /* 使用 OSIF 阻塞延时，每约 250 ms 翻转红灯。 */
        OSIF_TimeDelay(250U);
        (void)Gpio_Toggle(BOARD_LED_RED);
    }
}
