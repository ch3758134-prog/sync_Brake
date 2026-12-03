/**
 * @file w1_validation_test.c
 * @brief Host 验证 W1 的按键消抖、LED 心跳、失败返回及时间回绕。
 * @note 使用软件 mock，不证明 GPIO、中断或定时器实际硬件行为。
 */

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#include "board.h"
#include "evb_led.h"
#include "osif.h"
#include "timebase.h"
#include "w1_validation.h"

static uint32_t now_ms;
static uint32_t key1_edges;
static bool key1_pressed;
static bool key2_pressed;
static bool timebase_ready = true;
static bool input_ok = true;
static bool led_write_ok = true;
static bool blue_on;
static bool green_on;
static bool red_on;

bool Timebase_IsReady(void)
{
    return timebase_ready;
}

uint32_t Timebase_NowMs(void)
{
    return now_ms;
}

bool Timebase_Elapsed(uint32_t start_ms, uint32_t duration_ms)
{
    return (uint32_t)(now_ms - start_ms) >= duration_ms;
}

bool Board_ReadKey1(bool *pressed)
{
    *pressed = key1_pressed;

    return input_ok;
}

bool Board_ReadKey2(bool *pressed)
{
    *pressed = key2_pressed;

    return input_ok;
}

uint32_t Board_Key1EdgeCount(void)
{
    return key1_edges;
}

bool EvbLed_Set(bool blue, bool green, bool red)
{
    if (!led_write_ok)
    {
        return false;
    }

    blue_on = blue;
    green_on = green;
    red_on = red;

    return true;
}

void OSIF_TimeDelay(const uint32_t delay)
{
    now_ms += delay;
}

status_t OSIF_SemaCreate(semaphore_t *const semaphore, const uint8_t value)
{
    *semaphore = value;

    return STATUS_SUCCESS;
}

status_t OSIF_SemaWait(semaphore_t *const semaphore, const uint32_t timeout)
{
    if (*semaphore != 0U)
    {
        --(*semaphore);

        return STATUS_SUCCESS;
    }

    now_ms += timeout;

    return STATUS_TIMEOUT;
}

status_t OSIF_SemaPost(semaphore_t *const semaphore)
{
    ++(*semaphore);

    return STATUS_SUCCESS;
}

static void Step(uint32_t elapsed_ms, bool expected_blue)
{
    now_ms += elapsed_ms;
    assert(W1Validation_Task());
    assert(blue_on == expected_blue);
    assert(green_on && !red_on);
}

int main(void)
{
    assert(!W1Validation_Task());
    timebase_ready = false;
    assert(!W1Validation_CheckOsif());
    assert(!W1Validation_Init());
    assert(!W1Validation_Task());
    timebase_ready = true;
    assert(W1Validation_CheckOsif());
    assert(now_ms == 12U);
    assert(W1Validation_Init());
    assert(!blue_on && green_on && !red_on);

    /* 正常心跳：500 ms 翻转。 */
    Step(499U, false);
    Step(1U, true);
    Step(500U, false);

    /* SW1 下降沿加稳定电平才切换速度；长按不重复。 */
    key1_pressed = true;
    ++key1_edges;
    Step(0U, false);
    Step(29U, false);
    Step(1U, false);
    Step(220U, true);
    Step(250U, false);
    key1_pressed = false;
    Step(0U, false);
    Step(30U, false);
    key1_pressed = true;
    ++key1_edges;
    Step(0U, false);
    Step(30U, false);
    Step(439U, false);
    Step(1U, true);

    /* SW2 覆盖显示；松开回到当前心跳状态。 */
    key2_pressed = true;
    Step(500U, true);
    key2_pressed = false;
    Step(0U, false);

    /* 失败不报告正常运行。 */
    input_ok = false;
    assert(!W1Validation_Task());
    input_ok = true;
    assert(!W1Validation_Task());
    assert(W1Validation_Init());
    led_write_ok = false;
    key2_pressed = true;
    assert(!W1Validation_Task());
    assert(!W1Validation_Init());
    led_write_ok = true;
    assert(!W1Validation_Task());
    key1_pressed = false;
    key2_pressed = false;

    /* 启动前旧 IRQ、释放时伪 IRQ、未稳定的短脉冲不能供后续按下使用。 */
    ++key1_edges;
    assert(W1Validation_Init());
    ++key1_edges;
    Step(0U, false);
    key1_pressed = true;
    ++key1_edges;
    Step(0U, false);
    Step(5U, false);
    key1_pressed = false;
    Step(0U, false);
    key1_pressed = true;
    Step(0U, false);
    Step(30U, false);
    Step(215U, false);
    Step(250U, true);

    /* 已经按住的按键不能借用初始化前的 IRQ 切换速度。 */
    assert(W1Validation_Init());
    Step(0U, false);
    Step(30U, false);
    Step(220U, false);
    Step(250U, true);
    key1_pressed = false;
    Step(0U, true);
    Step(30U, true);
    key1_edges = UINT32_MAX;
    Step(0U, true);
    key1_pressed = true;
    ++key1_edges;
    Step(0U, true);
    Step(30U, true);
    Step(190U, false);
    key1_pressed = false;

    /* 独立验证无符号时间回绕。 */
    now_ms = UINT32_MAX - 249U;
    assert(W1Validation_Init());
    Step(499U, false);
    Step(1U, true);

    return 0;
}
