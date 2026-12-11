/**
 * @file autosave_host_test.c
 * @brief 自动提交合并、许可、断电前旧记录及失败回读回归。
 */

#include "parameter_autosave.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct
{
    uint32_t slots[2][PARAMETER_STORE_WORDS];
    uint32_t erases;
    bool fail_erase;
    bool fail_after_commit;
} TestFlash;

static bool Read(void *context, uint8_t slot, uint32_t words[PARAMETER_STORE_WORDS])
{
    TestFlash *flash = context;
    memcpy(words, flash->slots[slot], sizeof(flash->slots[slot]));
    return true;
}

static bool Erase(void *context, uint8_t slot)
{
    TestFlash *flash = context;
    ++flash->erases;

    if (flash->fail_erase)
    {
        return false;
    }

    memset(flash->slots[slot], 0xFF, sizeof(flash->slots[slot]));
    return true;
}

static bool Program(void *context, uint8_t slot, uint8_t offset, const uint32_t *words, uint8_t count)
{
    TestFlash *flash = context;
    memcpy(&flash->slots[slot][offset], words, (size_t)count * sizeof(uint32_t));
    return !(flash->fail_after_commit && (offset == 7U));
}

int main(void)
{
    TestFlash flash = {0};
    memset(flash.slots, 0xFF, sizeof(flash.slots));
    const ParameterStore_Backend backend = {&flash, Read, Erase, Program};
    ParameterAutosave_State state;
    ParameterAutosave_Init(&state);
    ParameterStore_Value value = {1U, 3U, 5U};
    ParameterStore_Value observed;
    assert(ParameterAutosave_Queue(&state, &value, 10U, true));
    assert(ParameterAutosave_Run(&state, &backend, 10U, false) == PARAMETER_AUTOSAVE_PENDING);
    assert(flash.erases == 0U);
    assert(ParameterAutosave_Run(&state, &backend, 10U, true) == PARAMETER_AUTOSAVE_SAVED);
    assert(flash.erases == 1U);

    value.level = 6U;
    assert(ParameterAutosave_Queue(&state, &value, 100U, false));
    value.level = 7U;
    assert(ParameterAutosave_Queue(&state, &value, 300U, false));
    assert(ParameterAutosave_Run(&state, &backend, 799U, true) == PARAMETER_AUTOSAVE_PENDING);
    assert(ParameterStore_Load(&backend, 1U, &observed) == PARAMETER_STORE_OK);
    assert(observed.level == 5U && flash.erases == 1U);
    assert(ParameterAutosave_Run(&state, &backend, 800U, true) == PARAMETER_AUTOSAVE_SAVED);
    assert(ParameterStore_Load(&backend, 1U, &observed) == PARAMETER_STORE_OK);
    assert(observed.level == 7U && flash.erases == 2U);
    assert(ParameterAutosave_Queue(&state, &value, 900U, true));
    assert(ParameterAutosave_Run(&state, &backend, 900U, true) == PARAMETER_AUTOSAVE_SAVED);
    assert(flash.erases == 2U);

    value.level = 8U;
    flash.fail_after_commit = true;
    assert(ParameterAutosave_Queue(&state, &value, UINT32_MAX - 200U, false));
    assert(ParameterAutosave_Run(&state, &backend, 298U, true) == PARAMETER_AUTOSAVE_PENDING);
    assert(ParameterAutosave_Run(&state, &backend, 299U, true) == PARAMETER_AUTOSAVE_SAVED);
    assert(ParameterStore_Load(&backend, 1U, &observed) == PARAMETER_STORE_OK);
    assert(observed.level == 8U && flash.erases == 3U);
    flash.fail_after_commit = false;

    value.level = 9U;
    flash.fail_erase = true;
    assert(ParameterAutosave_Queue(&state, &value, 1000U, true));
    assert(ParameterAutosave_Run(&state, &backend, 1000U, true) == PARAMETER_AUTOSAVE_RETRY);
    assert(ParameterAutosave_Run(&state, &backend, 1999U, true) == PARAMETER_AUTOSAVE_PENDING);
    assert(ParameterAutosave_Run(&state, &backend, 2000U, true) == PARAMETER_AUTOSAVE_FAULT);
    assert(!ParameterAutosave_Queue(&state, &value, 2001U, true));
    assert(ParameterAutosave_Run(&state, &backend, 3000U, true) == PARAMETER_AUTOSAVE_FAULT);
    assert(flash.erases == 5U);
    assert(ParameterStore_Load(&backend, 1U, &observed) == PARAMETER_STORE_OK && observed.level == 8U);
    puts("PASS: parameter autosave");
    return 0;
}
