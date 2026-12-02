/**
 * @file board.c
 * @brief 板级初始化顺序、按键逻辑电平转换及共享 GPIO IRQ 分派。
 */

#include "board.h"

#include <stddef.h>

#include "board_cfg.h"
#include "interrupt.h"
#include "timer.h"
#include "timebase.h"

static bool leds_ready;

/* GPIO ISR 唯一写入；主循环读取对齐的 32 位计数。 */
static volatile uint32_t key1_edges;

void GPIO_IRQHandler(void);

Board_InitResult Board_Init(void)
{
    if (!Clock_Init(&Board_ClockConfig))
    {
        return BOARD_INIT_CLOCK_ERROR;
    }

    if (!Gpio_Init(Board_GpioConfig, BOARD_GPIO_COUNT))
    {
        return BOARD_INIT_GPIO_ERROR;
    }

    /* 即使后续模块初始化失败，GPIO 已成功配置，可尝试用 LED 报告。 */
    leds_ready = true;

    if (!Interrupt_CanWait() || !Timer_Init(BOARD_TIMER_PRIORITY) ||
        !Timebase_Init(BOARD_TIMEBASE_CHANNEL))
    {
        return BOARD_INIT_TIMER_ERROR;
    }

    /* 仅 SW1 使用 GPIO IRQ，SW2 由主循环读取。 */
    if (!Interrupt_Configure(INTERRUPT_GPIO, BOARD_GPIO_PRIORITY) ||
        !Gpio_ConfigureEdge(BOARD_KEY1, GPIO_EDGE_FALLING))
    {
        return BOARD_INIT_IRQ_ERROR;
    }

    Interrupt_Enable(INTERRUPT_GPIO);

    return BOARD_INIT_OK;
}

bool Board_LedsReady(void)
{
    return leds_ready;
}

uint32_t Board_Key1EdgeCount(void)
{
    return key1_edges;
}

/** @brief 将物理低电平转换为板级按下状态。 */
static bool ReadKey(uint8_t channel, bool *pressed)
{
    bool high;

    if ((pressed == NULL) || !Gpio_Read(channel, &high))
    {
        return false;
    }

    *pressed = !high;

    return true;
}

bool Board_ReadKey1(bool *pressed)
{
    return ReadKey(BOARD_KEY1, pressed);
}

bool Board_ReadKey2(bool *pressed)
{
    return ReadKey(BOARD_KEY2, pressed);
}

/** @brief 消费 SW1 的边沿事件；消抖和业务状态处理留在主循环。 */
void GPIO_IRQHandler(void)
{
    if (Gpio_TakeEdge(BOARD_KEY1))
    {
        ++key1_edges;
    }
}
