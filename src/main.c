/* W0：仅在 EVB Q64 Rev.A 验证启动和板载 LED，不控制制动输出。 */
#include <stdbool.h>
#include <stdint.h>
#include "device_registers.h"
#include "board_info.h"
#include "evb_led.h"

#define BOOT_DATA_EXPECTED (UINT32_C(0x42535730))
#define BOOT_CHECK_PASSED  (UINT32_C(0x50415353))
#define BOOT_CHECK_FAILED  (UINT32_C(0x4641494C))
#define TICK_HZ            (1000U)
#define LED_HALF_PERIOD_MS (500U)

/* 调试观测值；boot_result 仅表示 RW/ZI 检查结果。 */
static volatile uint32_t boot_data = BOOT_DATA_EXPECTED;
static volatile uint32_t boot_bss;
static volatile uint32_t boot_result;
static volatile BoardInfo_Snapshot boot_board_info;
static volatile bool boot_gpio_valid;
static volatile bool boot_systick_valid;

/* W0 专用：中断唯一写入，主循环只读取对齐的 32 位计数。 */
static volatile uint32_t tick_ms;
void SysTick_Handler(void);

void SysTick_Handler(void)
{
    ++tick_ms;
}

int main(void)
{
    BoardInfo_Snapshot info = {0};
    bool startup_ok = false;
    bool blue_on = false;
    uint32_t previous_ms;
    uint32_t now_ms;

    if ((boot_data == BOOT_DATA_EXPECTED) && (boot_bss == 0U))
    {
        boot_result = BOOT_CHECK_PASSED;
        startup_ok = BoardInfo_Read(&info);
        boot_board_info = info;
    }
    else
    {
        boot_result = BOOT_CHECK_FAILED;
    }

    boot_gpio_valid = EvbLed_Init();
    boot_systick_valid = false;
    if (boot_gpio_valid)
    {
        if (startup_ok && (__get_PRIMASK() == 0U) &&
            (info.core_hz >= TICK_HZ) &&
            ((info.core_hz % TICK_HZ) == 0U))
        {
            tick_ms = 0U;
            boot_systick_valid = (SysTick_Config(info.core_hz / TICK_HZ) == 0U);
        }
        /* GPIO 可用时，报告启动/时钟/定时器配置检查结果。 */
        EvbLed_Set(false, boot_systick_valid, !boot_systick_valid);
    }

    previous_ms = tick_ms;
    for (;;)
    {
        if (boot_systick_valid)
        {
            now_ms = tick_ms;
            /* 无符号差值支持计数回绕；不使用阻塞延时。 */
            if ((now_ms - previous_ms) >= LED_HALF_PERIOD_MS)
            {
                previous_ms = now_ms;
                blue_on = !blue_on;
                EvbLed_Set(blue_on, true, false);
            }
        }
    }
}
