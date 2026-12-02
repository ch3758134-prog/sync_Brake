/* W1 EVB 非功率验证入口。驱动和服务不依赖此测试逻辑。 */
#include <stdint.h>
#include <stdbool.h>
#include "board.h"
#include "board_info.h"
#include "evb_led.h"
#include "timebase.h"
#include "osif.h"
#define BOOT_DATA_EXPECTED UINT32_C(0x42535730)
static volatile uint32_t boot_data = BOOT_DATA_EXPECTED;
static volatile uint32_t boot_bss;
static volatile BoardInfo_Snapshot boot_board_info;
static volatile Board_InitResult boot_status;
static volatile bool boot_memory_ok;
static volatile bool osif_test_ok;
int main(void)
{
    BoardInfo_Snapshot info = {0};
    boot_memory_ok = (boot_data == BOOT_DATA_EXPECTED) && (boot_bss == 0U);
    if (!boot_memory_ok) { for (;;) {} }
    boot_status = Board_Init();
    (void)BoardInfo_Read(&info);
    boot_board_info = info;
    if (boot_status != BOARD_INIT_OK) {
        if (Board_LedsReady()) { EvbLed_Set(false, false, true); }
        for (;;) {}
    }
    /* SDK 延时、信号量超时使用同一 pTMR 计数；无 SysTick。 */
    semaphore_t test_sem;
    const uint32_t start = Timebase_NowMs();
    OSIF_TimeDelay(10U);
    osif_test_ok = Timebase_Elapsed(start, 10U) && OSIF_SemaCreate(&test_sem, 0U) == STATUS_SUCCESS &&
        OSIF_SemaWait(&test_sem, 2U) == STATUS_TIMEOUT && OSIF_SemaPost(&test_sem) == STATUS_SUCCESS &&
        OSIF_SemaWait(&test_sem, 0U) == STATUS_SUCCESS;
    if (!osif_test_ok) { EvbLed_Set(false, false, true); for (;;) {} }
    bool blue = false, displayed = false, fast = false, armed = true, candidate = false, stable = false;
    uint32_t previous = Timebase_NowMs(), changed = previous, seen_edges = 0U;
    EvbLed_Set(false, true, false);
    for (;;) {
        const uint32_t now = Timebase_NowMs();
        bool key1 = false, key2 = false;
        (void)Board_ReadKey1(&key1);
        (void)Board_ReadKey2(&key2);
        /* 30ms 软件消抖：必须观察到下降沿 IRQ 和稳定低电平。 */
        if (key1 != candidate) { candidate = key1; changed = now; }
        if (candidate != stable && (uint32_t)(now - changed) >= 30U) {
            stable = candidate;
            if (!stable) { armed = true; }
            else if (armed && Board_Key1EdgeCount() != seen_edges) {
                seen_edges = Board_Key1EdgeCount(); fast = !fast; armed = false;
            }
        }
        if ((uint32_t)(now - previous) >= (fast ? 250U : 500U)) { previous = now; blue = !blue; }
        /* SW2 按住时蓝灯常亮，验证独立输入轮询；释放恢复心跳。 */
        const bool requested = blue || key2;
        if (requested != displayed) { EvbLed_Set(requested, true, false); displayed = requested; }
    }
}
