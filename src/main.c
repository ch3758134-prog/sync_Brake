/**
 * @file main.c
 * @brief BrakeSync 程序入口：启动检查、板级初始化及 W1 验证调度。
 * @note 当前仅为 EVB 非功率验证版本，不允许实际制动执行。
 */

#include <stdbool.h>
#include <stdint.h>

#include "board.h"
#include "board_info.h"
#include "driver_validation.h"
#include "evb_led.h"
#include "w1_validation.h"

#define BOOT_DATA_EXPECTED UINT32_C(0x42535730)

/* 诊断入口：保留故障阶段与红灯写入结果，不宣称硬件安全状态。 */
typedef enum
{
    BOOT_FAILURE_NONE,
    BOOT_FAILURE_MEMORY,
    BOOT_FAILURE_BOARD,
    BOOT_FAILURE_CLOCK_OBSERVATION,
    BOOT_FAILURE_OSIF,
    BOOT_FAILURE_VALIDATION_INIT,
    BOOT_FAILURE_VALIDATION_RUNTIME,
    BOOT_FAILURE_DRIVER_VALIDATION
} Boot_Failure;

/* 启动诊断变量，仅供调试观测，不用于 ISR/任务同步。 */
static volatile uint32_t boot_data = BOOT_DATA_EXPECTED;
static volatile uint32_t boot_bss;
static volatile BoardInfo_Snapshot boot_board_info;
static volatile Board_InitResult boot_status;
static volatile bool boot_memory_ok;
static volatile bool osif_test_ok;

static volatile Boot_Failure boot_failure;
static volatile bool failure_led_written;

/**
 * @brief 记录当前验证失败原因；GPIO 可用时尝试点亮红灯并停止验证。
 * @note 仅适用于不连接制动功率的 EVB；不是产品故障保护或恢复策略。
 */
static void StopValidation(Boot_Failure failure, bool leds_available)
{
    boot_failure = failure;

    if (leds_available)
    {
        failure_led_written = EvbLed_Set(false, false, true);
    }

    for (;;)
    {
        /* 保持停驻，保留启动诊断证据，等待人工复位或调试。 */
    }
}

int main(void)
{
    BoardInfo_Snapshot info = {0};

    /* RW/ZI 样本检查不能替代全部 RAM 或 ECC 验证。 */
    boot_memory_ok = (boot_data == BOOT_DATA_EXPECTED) && (boot_bss == 0U);

    if (!boot_memory_ok)
    {
        StopValidation(BOOT_FAILURE_MEMORY, false);
    }

    /* 板级资源初始化，并保留时钟和复位原因快照。 */
    boot_status = Board_Init();
    const bool clock_valid = BoardInfo_Read(&info);
    boot_board_info = info;

    if (boot_status != BOARD_INIT_OK)
    {
        StopValidation(BOOT_FAILURE_BOARD, Board_LedsReady());
    }

    if (!clock_valid)
    {
        StopValidation(BOOT_FAILURE_CLOCK_OBSERVATION, Board_LedsReady());
    }

    /* 先执行专项自检，成功后才进入原有 LED/按键验证。 */
    if (!DriverValidation_Run())
    {
        StopValidation(BOOT_FAILURE_DRIVER_VALIDATION, Board_LedsReady());
    }

    /* 验证逻辑与基础驱动分离，main 只负责阶段组织与错误处理。 */
    osif_test_ok = W1Validation_CheckOsif();

    if (!osif_test_ok)
    {
        StopValidation(BOOT_FAILURE_OSIF, Board_LedsReady());
    }

    if (!W1Validation_Init())
    {
        StopValidation(BOOT_FAILURE_VALIDATION_INIT, Board_LedsReady());
    }

    for (;;)
    {
        if (!W1Validation_Task())
        {
            StopValidation(BOOT_FAILURE_VALIDATION_RUNTIME, Board_LedsReady());
        }
    }
}
