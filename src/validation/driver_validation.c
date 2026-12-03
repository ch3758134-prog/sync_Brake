/**
 * @file driver_validation.c
 * @brief 实板验证 IRQ、四通道 pTMR、Timebase 与裸机 OSIF。
 * @note 写操作通过正式驱动接口；CMSIS NVIC 仅用于独立读回观测。
 */

#include "driver_validation.h"

#include <stdint.h>
#include <stddef.h>

#include "board_cfg.h"
#include "device_registers.h"
#include "interrupt.h"
#include "osif.h"
#include "timebase.h"
#include "timer.h"

#define CHANNEL_COUNT            (3U)
#define PERIOD_1_MS              (10U)
#define PERIOD_2_MS              (20U)
#define PERIOD_3_MS              (50U)
#define RESTART_PERIOD_MS        (25U)
#define FIRST_WINDOW_MS          (1000U)
#define SHORT_WINDOW_MS          (400U)
#define MAX_STAGNANT_POLLS       (1000000U)
#define OSIF_TEST_DELAY_MS       (20U)
#define OSIF_TEST_TIMEOUT_MS     (30U)
#define OSIF_ISR_TIMEOUT_MS      (200U)
#define COUNT_TOLERANCE          (2U)

_Static_assert(BOARD_TIMEBASE_CHANNEL == 0U, "Timebase must retain channel 0");
_Static_assert(BOARD_TEST_TIMER_1 == 1U && BOARD_TEST_TIMER_2 == 2U &&
               BOARD_TEST_TIMER_3 == 3U, "Test channels must be 1, 2, 3");

typedef enum
{
    TEST_NOT_RUN = 0,
    TEST_RUNNING,
    TEST_PASS,
    TEST_FAIL
} Test_Result;

typedef enum
{
    STAGE_NONE = 0,
    STAGE_INTERRUPT,
    STAGE_TIMEBASE,
    STAGE_TIMER_PARALLEL,
    STAGE_TIMER_STOP,
    STAGE_TIMER_RESTART,
    STAGE_OSIF_BASIC,
    STAGE_OSIF_ISR,
    STAGE_CLEANUP
} Test_Stage;

/* Keil Watch 观测快照，主循环唯一写入。pass_mask 每阶段一位。 */
typedef struct
{
    Test_Result result;
    Test_Stage stage;
    uint32_t pass_mask;
    uint32_t irq_priority_gpio;
    uint32_t irq_priority_timer;
    uint32_t window_ms[3];
    uint32_t callback_delta[3][CHANNEL_COUNT];
    uint32_t cleanup_window_ms;
    uint32_t cleanup_delta[CHANNEL_COUNT];
    uint32_t delay_ms;
    uint32_t timeout_ms;
    uint32_t isr_wait_ms;
    uint32_t isr_wait_status;
    uint32_t isr_post_status;
    bool cleanup_ok;
} DriverValidation_Report;

static volatile DriverValidation_Report driver_validation;

/* ISR 唯一累加各自计数；主循环在短临界区内取得一致快照。 */
static volatile uint32_t callback_count[CHANNEL_COUNT];
static volatile bool isr_context_ok;
static volatile bool post_requested;
static volatile status_t post_status;
static semaphore_t isr_semaphore;

/* 仅验证入口操作测试通道的生命周期，绝不包含 Timebase 通道。 */
static uint32_t active_mask;

typedef struct
{
    uint32_t now_ms;
    uint32_t count[CHANNEL_COUNT];
} Timer_Snapshot;

static const uint8_t test_channels[CHANNEL_COUNT] =
{
    BOARD_TEST_TIMER_1,
    BOARD_TEST_TIMER_2,
    BOARD_TEST_TIMER_3
};

static void OnTimer1(void)
{
    ++callback_count[0];

    if (Interrupt_CanWait())
    {
        isr_context_ok = false;
    }
}

static void OnTimer2(void)
{
    ++callback_count[1];
}

static void OnTimer3(void)
{
    ++callback_count[2];

    if (post_requested)
    {
        post_requested = false;
        post_status = OSIF_SemaPost(&isr_semaphore);
    }
}

static void TakeSnapshot(Timer_Snapshot *snapshot)
{
    const uint32_t state = Interrupt_Lock();

    snapshot->now_ms = Timebase_NowMs();

    for (uint8_t index = 0U; index < CHANNEL_COUNT; ++index)
    {
        snapshot->count[index] = callback_count[index];
    }

    Interrupt_Unlock(state);
}

/* 轮询停滞保护只用于验证，不是有独立时钟依据的实时超时。 */
static bool WaitWindow(uint32_t start_ms, uint32_t duration_ms)
{
    uint32_t previous_ms = start_ms;
    uint32_t stagnant_polls = 0U;

    while (!Timebase_Elapsed(start_ms, duration_ms))
    {
        const uint32_t now_ms = Timebase_NowMs();

        if (now_ms != previous_ms)
        {
            previous_ms = now_ms;
            stagnant_polls = 0U;
        }
        else if (++stagnant_polls >= MAX_STAGNANT_POLLS)
        {
            return false;
        }
    }

    return true;
}

static bool TestInterrupt(void)
{
    driver_validation.irq_priority_gpio = NVIC_GetPriority(GPIO_IRQn);
    driver_validation.irq_priority_timer = NVIC_GetPriority(pTMR0_IRQn);

    if (!Interrupt_CanWait() ||
        (driver_validation.irq_priority_gpio != BOARD_GPIO_PRIORITY) ||
        (driver_validation.irq_priority_timer != BOARD_TIMER_PRIORITY) ||
        (NVIC_GetEnableIRQ(GPIO_IRQn) == 0U) ||
        (NVIC_GetEnableIRQ(pTMR0_IRQn) == 0U))
    {
        return false;
    }

    /* 只短暂切换 GPIO IRQ，保持 Timebase 所用 pTMR IRQ 可用。 */
    Interrupt_Disable(INTERRUPT_GPIO);
    const bool disabled = NVIC_GetEnableIRQ(GPIO_IRQn) == 0U;
    Interrupt_Enable(INTERRUPT_GPIO);
    const bool enabled = NVIC_GetEnableIRQ(GPIO_IRQn) != 0U;

    const uint32_t outer = Interrupt_Lock();
    const bool outer_masked = !Interrupt_CanWait();
    const uint32_t inner = Interrupt_Lock();
    Interrupt_Unlock(inner);
    const bool inner_restored = !Interrupt_CanWait();
    Interrupt_Unlock(outer);

    return disabled && enabled && outer_masked && inner_restored &&
           (outer == 0U) && (inner == 1U) && Interrupt_CanWait() &&
           !Interrupt_Configure((Interrupt_Channel)99, 0U);
}

static bool TestTimebase(void)
{
    if (!Timebase_IsReady())
    {
        return false;
    }

    const uint32_t start_ms = Timebase_NowMs();

    if (!WaitWindow(start_ms, 20U))
    {
        return false;
    }

    /* 同一快照下检查边界，不在屏蔽中断期间等待。 */
    const uint32_t state = Interrupt_Lock();
    const uint32_t now_ms = Timebase_NowMs();
    const bool valid = Timebase_Elapsed(now_ms - 10U, 10U) &&
                       !Timebase_Elapsed(now_ms - 10U, 11U) &&
                       (OSIF_GetMilliseconds() == now_ms);
    Interrupt_Unlock(state);

    return valid;
}

static bool StartChannel(uint8_t channel)
{
    if (!Timer_Start(channel))
    {
        return false;
    }

    active_mask |= UINT32_C(1) << channel;

    return true;
}

static bool StopChannel(uint8_t channel)
{
    if (!Timer_Stop(channel))
    {
        return false;
    }

    active_mask &= ~(UINT32_C(1) << channel);

    return true;
}

static bool StopTestChannels(void)
{
    bool stopped = true;

    for (uint8_t index = 0U; index < CHANNEL_COUNT; ++index)
    {
        const uint8_t channel = test_channels[index];

        if (((active_mask & (UINT32_C(1) << channel)) != 0U) && !StopChannel(channel))
        {
            stopped = false;
        }
    }

    return stopped && (active_mask == 0U);
}

/* 停止后继续观察 CH0 和三个已停通道，避免只依赖 Stop 返回值。 */
static bool CheckCleanup(void)
{
    Timer_Snapshot start;
    Timer_Snapshot end;

    TakeSnapshot(&start);

    if (!WaitWindow(start.now_ms, 100U))
    {
        return false;
    }

    TakeSnapshot(&end);
    driver_validation.cleanup_window_ms = end.now_ms - start.now_ms;
    bool valid = driver_validation.cleanup_window_ms >= 100U;

    for (uint8_t index = 0U; index < CHANNEL_COUNT; ++index)
    {
        const uint32_t delta = end.count[index] - start.count[index];
        driver_validation.cleanup_delta[index] = delta;
        valid = valid && (delta == 0U);
    }

    return valid;
}

/* 对照 CH0 的 tick 检查其他通道事件数量；不能证明绝对时间精度。 */
static bool MeasureWindow(uint8_t window, uint32_t duration_ms,
                          const uint32_t periods_ms[CHANNEL_COUNT])
{
    Timer_Snapshot start;
    Timer_Snapshot end;

    TakeSnapshot(&start);

    if (!WaitWindow(start.now_ms, duration_ms))
    {
        return false;
    }

    TakeSnapshot(&end);
    const uint32_t elapsed_ms = end.now_ms - start.now_ms;
    driver_validation.window_ms[window] = elapsed_ms;
    bool valid = elapsed_ms >= duration_ms;

    for (uint8_t index = 0U; index < CHANNEL_COUNT; ++index)
    {
        const uint32_t delta = end.count[index] - start.count[index];
        const uint32_t period = periods_ms[index];
        driver_validation.callback_delta[window][index] = delta;

        if (period == 0U)
        {
            valid = valid && (delta == 0U);
        }
        else
        {
            const uint32_t expected = elapsed_ms / period;
            const uint32_t error = (delta > expected) ? delta - expected : expected - delta;
            valid = valid && (delta != 0U) && (error <= COUNT_TOLERANCE);
        }
    }

    return valid && isr_context_ok;
}

static bool TestParallelTimers(void)
{
    const uint32_t periods[CHANNEL_COUNT] = {PERIOD_1_MS, PERIOD_2_MS, PERIOD_3_MS};

    if (StartChannel(BOARD_TEST_TIMER_1))
    {
        return false;
    }

    if (Timer_Configure(BOARD_TEST_TIMER_1, 0U, OnTimer1) ||
        Timer_Configure(BOARD_TEST_TIMER_1, 10000U, NULL) ||
        Timer_Configure(4U, 10000U, OnTimer1))
    {
        return false;
    }

    if (!Timer_Configure(BOARD_TEST_TIMER_1, PERIOD_1_MS * 1000U, OnTimer1) ||
        !Timer_Configure(BOARD_TEST_TIMER_2, PERIOD_2_MS * 1000U, OnTimer2) ||
        !Timer_Configure(BOARD_TEST_TIMER_3, PERIOD_3_MS * 1000U, OnTimer3) ||
        !StartChannel(BOARD_TEST_TIMER_1) ||
        !StartChannel(BOARD_TEST_TIMER_2) ||
        !StartChannel(BOARD_TEST_TIMER_3))
    {
        return false;
    }

    if (Timer_Start(BOARD_TEST_TIMER_1) ||
        Timer_Configure(BOARD_TEST_TIMER_1, 10000U, OnTimer1))
    {
        return false;
    }

    return MeasureWindow(0U, FIRST_WINDOW_MS, periods);
}

static bool TestStoppedTimer(void)
{
    const uint32_t periods[CHANNEL_COUNT] = {PERIOD_1_MS, 0U, PERIOD_3_MS};

    return StopChannel(BOARD_TEST_TIMER_2) &&
           !Timer_Stop(BOARD_TEST_TIMER_2) &&
           MeasureWindow(1U, SHORT_WINDOW_MS, periods);
}

static bool TestRestartedTimer(void)
{
    const uint32_t periods[CHANNEL_COUNT] = {PERIOD_1_MS, RESTART_PERIOD_MS, PERIOD_3_MS};

    return Timer_Configure(BOARD_TEST_TIMER_2, RESTART_PERIOD_MS * 1000U, OnTimer2) &&
           StartChannel(BOARD_TEST_TIMER_2) &&
           MeasureWindow(2U, SHORT_WINDOW_MS, periods);
}

static bool TestOsifBasic(void)
{
    semaphore_t semaphore;
    mutex_t mutex;
    uint32_t start_ms = Timebase_NowMs();

    OSIF_TimeDelay(OSIF_TEST_DELAY_MS);
    driver_validation.delay_ms = Timebase_NowMs() - start_ms;

    if ((driver_validation.delay_ms < OSIF_TEST_DELAY_MS) ||
        (driver_validation.delay_ms > OSIF_TEST_DELAY_MS + 2U) ||
        (OSIF_SemaCreate(&semaphore, 0U) != STATUS_SUCCESS) ||
        (OSIF_SemaWait(&semaphore, 0U) != STATUS_TIMEOUT))
    {
        return false;
    }

    start_ms = Timebase_NowMs();
    const status_t timed_wait = OSIF_SemaWait(&semaphore, OSIF_TEST_TIMEOUT_MS);
    driver_validation.timeout_ms = Timebase_NowMs() - start_ms;

    if ((timed_wait != STATUS_TIMEOUT) ||
        (driver_validation.timeout_ms < OSIF_TEST_TIMEOUT_MS) ||
        (driver_validation.timeout_ms > OSIF_TEST_TIMEOUT_MS + 2U) ||
        (OSIF_SemaPost(&semaphore) != STATUS_SUCCESS) ||
        (OSIF_SemaWait(&semaphore, 0U) != STATUS_SUCCESS) ||
        (OSIF_SemaDestroy(&semaphore) != STATUS_SUCCESS) ||
        (OSIF_SemaCreate(&semaphore, UINT8_MAX) != STATUS_SUCCESS) ||
        (OSIF_SemaPost(&semaphore) != STATUS_ERROR) ||
        (semaphore != UINT8_MAX))
    {
        return false;
    }

    const uint32_t state = Interrupt_Lock();
    const bool blocked = OSIF_SemaWait(&semaphore, 1U) == STATUS_ERROR;
    const bool still_masked = !Interrupt_CanWait();
    Interrupt_Unlock(state);

    return blocked && still_masked && Interrupt_CanWait() &&
           (OSIF_SemaDestroy(&semaphore) == STATUS_SUCCESS) &&
           (OSIF_MutexCreate(&mutex) == STATUS_SUCCESS) &&
           (OSIF_MutexLock(&mutex, 0U) == STATUS_SUCCESS) &&
           (OSIF_MutexUnlock(&mutex) == STATUS_SUCCESS) &&
           (OSIF_MutexDestroy(&mutex) == STATUS_SUCCESS) &&
           (OSIF_SemaPost(NULL) == STATUS_ERROR);
}

static bool TestOsifIsr(void)
{
    if (OSIF_SemaCreate(&isr_semaphore, 0U) != STATUS_SUCCESS)
    {
        return false;
    }

    const uint32_t state = Interrupt_Lock();
    const uint32_t start_ms = Timebase_NowMs();
    post_status = STATUS_ERROR;
    post_requested = true;
    Interrupt_Unlock(state);

    const status_t wait_status = OSIF_SemaWait(&isr_semaphore, OSIF_ISR_TIMEOUT_MS);
    driver_validation.isr_wait_ms = Timebase_NowMs() - start_ms;

    const uint32_t cleanup_state = Interrupt_Lock();
    post_requested = false;
    driver_validation.isr_post_status = (uint32_t)post_status;
    driver_validation.isr_wait_status = (uint32_t)wait_status;
    Interrupt_Unlock(cleanup_state);

    return (wait_status == STATUS_SUCCESS) &&
           (driver_validation.isr_post_status == (uint32_t)STATUS_SUCCESS) &&
           (driver_validation.isr_wait_ms < OSIF_ISR_TIMEOUT_MS) &&
           (OSIF_SemaDestroy(&isr_semaphore) == STATUS_SUCCESS);
}

/* 阶段编号与 pass_mask 位对应，失败保留阶段而不覆盖原始证据。 */
static bool RunStage(Test_Stage stage, bool (*test)(void))
{
    driver_validation.stage = stage;

    if (!test())
    {
        return false;
    }

    driver_validation.pass_mask |= UINT32_C(1) << ((uint32_t)stage - 1U);

    return true;
}

bool DriverValidation_Run(void)
{
    driver_validation.result = TEST_RUNNING;
    driver_validation.pass_mask = 0U;
    driver_validation.cleanup_ok = false;
    isr_context_ok = true;

    const bool passed = RunStage(STAGE_INTERRUPT, TestInterrupt) &&
                        RunStage(STAGE_TIMEBASE, TestTimebase) &&
                        RunStage(STAGE_TIMER_PARALLEL, TestParallelTimers) &&
                        RunStage(STAGE_TIMER_STOP, TestStoppedTimer) &&
                        RunStage(STAGE_TIMER_RESTART, TestRestartedTimer) &&
                        RunStage(STAGE_OSIF_BASIC, TestOsifBasic) &&
                        RunStage(STAGE_OSIF_ISR, TestOsifIsr);

    /* 无论成功失败都停止已启动的测试通道，不影响 CH0。 */
    driver_validation.cleanup_ok = StopTestChannels();

    if (passed)
    {
        driver_validation.stage = STAGE_CLEANUP;
        driver_validation.cleanup_ok = driver_validation.cleanup_ok && CheckCleanup();

        if (driver_validation.cleanup_ok)
        {
            driver_validation.pass_mask |= UINT32_C(1) << ((uint32_t)STAGE_CLEANUP - 1U);
        }
    }

    const bool success = passed && driver_validation.cleanup_ok;
    driver_validation.result = success ? TEST_PASS : TEST_FAIL;

    return success;
}
