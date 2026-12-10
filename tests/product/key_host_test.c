/**
 * @file key_host_test.c
 * @brief 单键启动抑制、消抖、短长按、卡键与异常回归。
 */

#include "key_input.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    KeyInput_State state;
    KeyInput_Init(&state);

    for (uint32_t ms = 0U; ms <= 100U; ms += 10U)
    {
        assert(KeyInput_Update(&state, true, true, ms) == KEY_EVENT_NONE);
    }

    for (uint32_t ms = 110U; ms <= 150U; ms += 10U)
    {
        assert(KeyInput_Update(&state, false, true, ms) == KEY_EVENT_NONE);
    }

    for (uint32_t ms = 160U; ms <= 200U; ms += 10U)
    {
        assert(KeyInput_Update(&state, true, true, ms) == KEY_EVENT_NONE);
    }

    for (uint32_t ms = 210U; ms < 240U; ms += 10U)
    {
        assert(KeyInput_Update(&state, false, true, ms) == KEY_EVENT_NONE);
    }

    assert(KeyInput_Update(&state, false, true, 240U) == KEY_EVENT_SHORT);

    for (uint32_t ms = 250U; ms < 880U; ms += 10U)
    {
        assert(KeyInput_Update(&state, true, true, ms) == KEY_EVENT_NONE);
    }

    assert(KeyInput_Update(&state, true, true, 880U) == KEY_EVENT_LONG);

    for (uint32_t ms = 890U; ms < 10280U; ms += 10U)
    {
        assert(KeyInput_Update(&state, true, true, ms) == KEY_EVENT_NONE);
    }

    assert(KeyInput_Update(&state, true, true, 10280U) == KEY_EVENT_FAULT);
    assert(KeyInput_Update(&state, true, true, 10290U) == KEY_EVENT_NONE);
    assert(KeyInput_Update(&state, true, false, 10300U) == KEY_EVENT_FAULT);
    assert(KeyInput_Update(&state, false, true, 10310U) == KEY_EVENT_NONE);
    assert(KeyInput_Update(&state, false, true, 10400U) == KEY_EVENT_FAULT);
    puts("PASS: key input");
    return 0;
}
