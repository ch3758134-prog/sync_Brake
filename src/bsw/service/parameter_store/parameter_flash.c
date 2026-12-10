/**
 * @file parameter_flash.c
 * @brief 固定低字节序的双槽 Flash 适配；沿用现有驱动范围限制。
 */

#include "parameter_flash.h"

#include <stddef.h>

#include "flash.h"

#define SECTOR_BYTES (512U)
#define WORD_BYTES   (4U)

static bool Read(void *context, uint8_t slot, uint32_t words[PARAMETER_STORE_WORDS])
{
    const ParameterFlash_Context *flash = context;
    uint8_t bytes[PARAMETER_STORE_WORDS * WORD_BYTES];

    if ((slot >= 2U) || (Flash_Read(flash->offset[slot], bytes, sizeof(bytes)) != FLASH_RESULT_OK))
    {
        return false;
    }

    for (uint8_t index = 0U; index < PARAMETER_STORE_WORDS; ++index)
    {
        const uint8_t *b = &bytes[index * WORD_BYTES];
        words[index] = (uint32_t)b[0] | ((uint32_t)b[1] << 8U) |
                       ((uint32_t)b[2] << 16U) | ((uint32_t)b[3] << 24U);
    }

    return true;
}

static bool Erase(void *context, uint8_t slot)
{
    const ParameterFlash_Context *flash = context;
    return (slot < 2U) && (Flash_EraseSector(flash->offset[slot]) == FLASH_RESULT_OK);
}

static bool Program(void *context, uint8_t slot, uint8_t offset, const uint32_t *words, uint8_t count)
{
    const ParameterFlash_Context *flash = context;

    if ((slot >= 2U) || (words == NULL) || (offset >= PARAMETER_STORE_WORDS) ||
        (count == 0U) || (count > PARAMETER_STORE_WORDS - offset))
    {
        return false;
    }

    /* LE0 SRAM 为小端；驱动要求源缓冲在 SRAM，复制避免引用只读 Flash。 */
    uint32_t buffer[PARAMETER_STORE_WORDS];

    for (uint8_t index = 0U; index < count; ++index)
    {
        buffer[index] = words[index];
    }

    return Flash_Program(flash->offset[slot] + (uint32_t)offset * WORD_BYTES, buffer, count) == FLASH_RESULT_OK;
}

bool ParameterFlash_Bind(ParameterFlash_Context *context, ParameterStore_Backend *backend)
{
    if ((context == NULL) || (backend == NULL) || (context->offset[0] == context->offset[1]) ||
        ((context->offset[0] % SECTOR_BYTES) != 0U) || ((context->offset[1] % SECTOR_BYTES) != 0U) ||
        (context->offset[0] > UINT32_MAX - SECTOR_BYTES) || (context->offset[1] > UINT32_MAX - SECTOR_BYTES))
    {
        return false;
    }

    const ParameterStore_Backend value = {context, Read, Erase, Program};
    *backend = value;
    return true;
}
