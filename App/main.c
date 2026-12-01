#include "system_init.h"
#include "time_service.h"
#include "test_runner.h"

/* Keil Watch: BS_STATUS_OK 表示当前测试入口运行正常。*/
volatile bs_status_t g_brakesync_test_status = BS_STATUS_NOT_INITIALIZED;

int main(void)
{
    if (system_init() != SYSTEM_INIT_OK) {
        for (;;) { /* 时钟或外设引脚初始化失败。 */ }
    }

    time_service_init();
    g_brakesync_test_status = test_runner_init(time_service_now_ms());
    if (g_brakesync_test_status != BS_STATUS_OK) {
        for (;;) { /* 在 Keil Watch 查看状态。 */ }
    }

    for (;;) {
        g_brakesync_test_status = test_runner_run_once(time_service_now_ms());
        if (g_brakesync_test_status != BS_STATUS_OK) {
            for (;;) { /* 保留错误状态供调试。 */ }
        }
    }
}
