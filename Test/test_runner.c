#include "test_runner.h"
#include "test_config.h"

#if (BRAKESYNC_TEST_MODE == BRAKESYNC_TEST_GPIO)
#include "test_gpio.h"
#elif (BRAKESYNC_TEST_MODE == BRAKESYNC_TEST_TIMEBASE)
#include "test_timebase.h"
#elif (BRAKESYNC_TEST_MODE == BRAKESYNC_TEST_UART1)
#include "test_uart1.h"
#else
#error "Invalid BRAKESYNC_TEST_MODE"
#endif

bs_status_t test_runner_init(uint32_t now_ms)
{
#if (BRAKESYNC_TEST_MODE == BRAKESYNC_TEST_GPIO)
    return test_gpio_init(now_ms);
#elif (BRAKESYNC_TEST_MODE == BRAKESYNC_TEST_TIMEBASE)
    return test_timebase_init(now_ms);
#else
    (void)now_ms;
    return test_uart1_init() ? BS_STATUS_OK : BS_STATUS_IO_ERROR;
#endif
}

bs_status_t test_runner_run_once(uint32_t now_ms)
{
#if (BRAKESYNC_TEST_MODE == BRAKESYNC_TEST_GPIO)
    return test_gpio_run_once(now_ms);
#elif (BRAKESYNC_TEST_MODE == BRAKESYNC_TEST_TIMEBASE)
    return test_timebase_run_once(now_ms);
#else
    (void)now_ms;
    test_uart1_run_once();
    return BS_STATUS_OK;
#endif
}
