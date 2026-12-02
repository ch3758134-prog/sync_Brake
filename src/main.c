/* Base：非功率启动观测，不初始化引脚、定时器或执行输出。 */
#include <stdint.h>
#include "board_info.h"

#define BOOT_DATA_EXPECTED (UINT32_C(0x42535730))
#define BOOT_CHECK_PASSED  (UINT32_C(0x50415353))
#define BOOT_CHECK_FAILED  (UINT32_C(0x4641494C))

/* 仅供调试器观察；不用于任务/中断同步。 */
static volatile uint32_t boot_data = BOOT_DATA_EXPECTED;
static volatile uint32_t boot_bss;
static volatile uint32_t boot_result;
static volatile BoardInfo_Snapshot boot_board_info;

int main(void)
{
    BoardInfo_Snapshot info = {0};

    if ((boot_data == BOOT_DATA_EXPECTED) && (boot_bss == UINT32_C(0)))
    {
        boot_result = BOOT_CHECK_PASSED;
        /* 读取成功与否通过快照的 clock_valid 对外观察。 */
        if (!BoardInfo_Read(&info))
        {
            info.clock_valid = false;
        }
        /* 仅发布观测快照；clock_valid 显式保留读取结果。 */
        boot_board_info = info;
    }
    else
    {
        boot_result = BOOT_CHECK_FAILED;
    }

    /* 初始验证工程有意停驻，不是正式调度器。 */
    for (;;)
    {
    }
}
