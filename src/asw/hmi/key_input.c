/**
 * @file key_input.c
 * @brief 单键状态、启动抑制和有界按键事件。
 */

#include "key_input.h"

#include <stddef.h>

#define DEBOUNCE_MS (30U)
#define LONG_MS     (600U)
#define STUCK_MS    (10000U)
#define MAX_GAP_MS  (50U)

void KeyInput_Init(KeyInput_State *state)
{
    if (state != NULL)
    {
        *state = (KeyInput_State){0};
    }
}

KeyInput_Event KeyInput_Update(KeyInput_State *state, bool pressed, bool valid, uint32_t now_ms)
{
    if (state == NULL)
    {
        return KEY_EVENT_FAULT;
    }

    if (!valid || (state->seen && ((now_ms - state->last_ms) > MAX_GAP_MS)))
    {
        KeyInput_Init(state);
        return KEY_EVENT_FAULT;
    }

    state->last_ms = now_ms;

    if (!state->seen || (pressed != state->candidate))
    {
        state->seen = true;
        state->candidate = pressed;
        state->candidate_ms = now_ms;
    }

    if ((now_ms - state->candidate_ms) >= DEBOUNCE_MS)
    {
        if (!state->armed && !pressed)
        {
            state->armed = true;
            state->pressed = false;
            state->long_sent = false;
        }
        else if (state->armed && (pressed != state->pressed))
        {
            state->pressed = pressed;

            if (pressed)
            {
                state->pressed_ms = now_ms;
                state->long_sent = false;
            }
            else if (!state->long_sent)
            {
                return KEY_EVENT_SHORT;
            }
        }
    }

    if (state->armed && state->pressed)
    {
        const uint32_t duration = now_ms - state->pressed_ms;

        if (duration >= STUCK_MS)
        {
            state->armed = false;
            return KEY_EVENT_FAULT;
        }

        if (pressed && !state->long_sent && (duration >= LONG_MS))
        {
            state->long_sent = true;
            return KEY_EVENT_LONG;
        }
    }

    return KEY_EVENT_NONE;
}
