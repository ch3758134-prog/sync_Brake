#include "board.h"
#include "board_cfg.h"
#include "interrupt.h"
#include "timer.h"
#include "timebase.h"
static bool leds_ready;
static volatile uint32_t key1_edges;
void GPIO_IRQHandler(void);
Board_InitResult Board_Init(void)
{
    if (!Clock_Init(&Board_ClockConfig)) { return BOARD_INIT_CLOCK_ERROR; }
    if (!Gpio_Init(Board_GpioConfig, BOARD_GPIO_COUNT)) { return BOARD_INIT_GPIO_ERROR; }
    leds_ready = true;
    if (!Interrupt_CanWait() || !Timer_Init(BOARD_TIMER_PRIORITY) || !Timebase_Init(BOARD_TIMEBASE_CHANNEL)) { return BOARD_INIT_TIMER_ERROR; }
    if (!Interrupt_Configure(INTERRUPT_GPIO, BOARD_GPIO_PRIORITY) ||
        !Gpio_ConfigureEdge(BOARD_KEY1, GPIO_EDGE_FALLING)) { return BOARD_INIT_IRQ_ERROR; }
    Interrupt_Enable(INTERRUPT_GPIO);
    return BOARD_INIT_OK;
}
bool Board_LedsReady(void) { return leds_ready; }
uint32_t Board_Key1EdgeCount(void) { return key1_edges; }
static bool ReadKey(uint8_t channel, bool *pressed)
{
    bool high;
    if (pressed == 0 || !Gpio_Read(channel, &high)) { return false; }
    *pressed = !high;
    return true;
}
bool Board_ReadKey1(bool *pressed) { return ReadKey(BOARD_KEY1, pressed); }
bool Board_ReadKey2(bool *pressed) { return ReadKey(BOARD_KEY2, pressed); }
void GPIO_IRQHandler(void) { if (Gpio_TakeEdge(BOARD_KEY1)) { ++key1_edges; } }
