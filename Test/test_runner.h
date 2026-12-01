#ifndef BRAKESYNC_TEST_RUNNER_H
#define BRAKESYNC_TEST_RUNNER_H
#include <stdint.h>
#include "bs_status.h"

/* 统一测试入口；实际测试实现在 test_gpio/test_timebase/test_uart1。 */
bs_status_t test_runner_init(uint32_t now_ms);
bs_status_t test_runner_run_once(uint32_t now_ms);

#endif /* BRAKESYNC_TEST_RUNNER_H */
