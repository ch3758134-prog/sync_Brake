/**
 * @file w1_validation.c
 * @brief W1 非功率验证：OSIF 自检、SW1 边沿消抖、SW2 电平及 LED 心跳。
 * @note 仅用于评估板观测，不是正式调度器或产品级按键模块。
 */

#include "w1_validation.h"

#include <stdint.h>

#include "board.h"
#include "evb_led.h"
#include "osif.h"
#include "timebase.h"

#define OSIF_DELAY_TEST_MS         (10U)
#define OSIF_SEMAPHORE_TIMEOUT_MS  (2U)
#define KEY_DEBOUNCE_MS            (30U)
#define LED_NORMAL_INTERVAL_MS     (500U)
#define LED_FAST_INTERVAL_MS       (250U)

/* SW1 消抖与中断事件消费状态，仅由主循环访问。 */
typedef struct
{
    bool candidate_pressed;
    bool stable_pressed;
    bool candidate_has_edge;
    uint32_t changed_ms;
    uint32_t observed_edges;
} KeyValidation_State;

/* 心跳逻辑状态与最终显示状态分开，SW2 可以覆盖蓝灯显示。 */
typedef struct
{
    bool heartbeat_on;
    bool displayed_on;
    bool fast_mode;
    uint32_t last_toggle_ms;
} LedValidation_State;

static KeyValidation_State key1_state;
static LedValidation_State led_state;
static bool validation_ready;

bool W1Validation_CheckOsif(void)
{
    semaphore_t test_semaphore;

    if (!Timebase_IsReady())
    {
        return false;
    }

    const uint32_t start_ms = Timebase_NowMs();

    /* 通过统一时间基准检查延时、空信号量超时及投递后的立即获取。 */
    OSIF_TimeDelay(OSIF_DELAY_TEST_MS);

    if (!Timebase_Elapsed(start_ms, OSIF_DELAY_TEST_MS))
    {
        return false;
    }

    if (OSIF_SemaCreate(&test_semaphore, 0U) != STATUS_SUCCESS)
    {
        return false;
    }

    return (OSIF_SemaWait(&test_semaphore, OSIF_SEMAPHORE_TIMEOUT_MS) == STATUS_TIMEOUT) &&
           (OSIF_SemaPost(&test_semaphore) == STATUS_SUCCESS) &&
           (OSIF_SemaWait(&test_semaphore, 0U) == STATUS_SUCCESS);
}

bool W1Validation_Init(void)
{
    validation_ready = false;

    if (!Timebase_IsReady())
    {
        return false;
    }

    const uint32_t now_ms = Timebase_NowMs();

    key1_state = (KeyValidation_State){0};
    key1_state.changed_ms = now_ms;
    key1_state.observed_edges = Board_Key1EdgeCount();

    led_state = (LedValidation_State){0};
    led_state.last_toggle_ms = now_ms;

    validation_ready = EvbLed_Set(false, true, false);

    return validation_ready;
}

/** @brief 仅当前采样到的按下候选过程可使用新 IRQ 证据。 */
static void UpdateKey1(bool pressed, uint32_t now_ms, uint32_t edge_count)
{
    const bool new_edge = edge_count != key1_state.observed_edges;
    key1_state.observed_edges = edge_count;

    if (!pressed)
    {
        /* 已观察到释放，丢弃未用于有效按下的旧边沿。 */
        key1_state.candidate_has_edge = false;
    }
    else if (new_edge)
    {
        key1_state.candidate_has_edge = true;
    }

    if (pressed != key1_state.candidate_pressed)
    {
        key1_state.candidate_pressed = pressed;
        key1_state.changed_ms = now_ms;
    }

    if ((key1_state.candidate_pressed == key1_state.stable_pressed) ||
        ((uint32_t)(now_ms - key1_state.changed_ms) < KEY_DEBOUNCE_MS))
    {
        return;
    }

    key1_state.stable_pressed = key1_state.candidate_pressed;

    /* 只有稳定状态从释放转为按下时才切换，长按不会重复。 */
    if (key1_state.stable_pressed && key1_state.candidate_has_edge)
    {
        led_state.fast_mode = !led_state.fast_mode;
    }

    key1_state.candidate_has_edge = false;
}

/** @brief 使用统一毫秒时间基准更新心跳，SW2 按住时强制显示蓝灯。 */
static bool UpdateLed(bool key2_pressed, uint32_t now_ms)
{
    const uint32_t interval_ms = led_state.fast_mode ? LED_FAST_INTERVAL_MS : LED_NORMAL_INTERVAL_MS;

    if ((uint32_t)(now_ms - led_state.last_toggle_ms) >= interval_ms)
    {
        led_state.last_toggle_ms = now_ms;
        led_state.heartbeat_on = !led_state.heartbeat_on;
    }

    const bool requested_on = led_state.heartbeat_on || key2_pressed;

    if (requested_on != led_state.displayed_on)
    {
        if (!EvbLed_Set(requested_on, true, false))
        {
            return false;
        }

        led_state.displayed_on = requested_on;
    }

    return true;
}

bool W1Validation_Task(void)
{
    if (!validation_ready || !Timebase_IsReady())
    {
        validation_ready = false;

        return false;
    }

    const uint32_t now_ms = Timebase_NowMs();
    const uint32_t edge_count = Board_Key1EdgeCount();
    bool key1_pressed = false;
    bool key2_pressed = false;

    /* 不把 GPIO 读取失败伪装为按键释放。 */
    if (!Board_ReadKey1(&key1_pressed) || !Board_ReadKey2(&key2_pressed))
    {
        validation_ready = false;

        return false;
    }

    UpdateKey1(key1_pressed, now_ms, edge_count);
    validation_ready = UpdateLed(key2_pressed, now_ms);

    return validation_ready;
}
