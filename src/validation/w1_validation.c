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
    bool press_armed;
    uint32_t changed_ms;
    uint32_t consumed_edges;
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

bool W1Validation_CheckOsif(void)
{
    semaphore_t test_semaphore;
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
    const uint32_t now_ms = Timebase_NowMs();

    key1_state = (KeyValidation_State){0};
    key1_state.press_armed = true;
    key1_state.changed_ms = now_ms;

    led_state = (LedValidation_State){0};
    led_state.last_toggle_ms = now_ms;

    return EvbLed_Set(false, true, false);
}

/** @brief SW1 同时满足稳定低电平和新 IRQ 事件后，才切换心跳速度。 */
static void UpdateKey1(bool pressed, uint32_t now_ms)
{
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

    if (!key1_state.stable_pressed)
    {
        /* 稳定释放后才接受下一次按下，长按不重复切换。 */
        key1_state.press_armed = true;
    }
    else if (key1_state.press_armed && (Board_Key1EdgeCount() != key1_state.consumed_edges))
    {
        key1_state.consumed_edges = Board_Key1EdgeCount();
        led_state.fast_mode = !led_state.fast_mode;
        key1_state.press_armed = false;
    }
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
    const uint32_t now_ms = Timebase_NowMs();
    bool key1_pressed = false;
    bool key2_pressed = false;

    /* 不把 GPIO 读取失败伪装为按键释放。 */
    if (!Board_ReadKey1(&key1_pressed) || !Board_ReadKey2(&key2_pressed))
    {
        return false;
    }

    UpdateKey1(key1_pressed, now_ms);

    return UpdateLed(key2_pressed, now_ms);
}
