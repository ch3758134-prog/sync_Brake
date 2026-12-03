/**
 * @file flash.c
 * @brief 基于 SDK EFM 的 Data Flash 限区擦写及回读校验。
 */

#include "flash.h"

#include <stddef.h>

#include "bs_clock.h"
#include "flash_driver.h"
#include "flash_hw_access.h"
#include "interrupt.h"

static flash_state_t state;
static Flash_Config region;
static bool attempted;
static bool ready;

static bool InRegion(uint32_t offset, uint32_t size)
{
    return (size != 0U) && (offset < region.size_bytes) && (size <= (region.size_bytes - offset));
}

static Flash_Result AccessStatus(uint32_t offset, uint32_t size, bool write)
{
    if (!ready || !Interrupt_CanWait())
    {
        return FLASH_RESULT_NOT_READY;
    }

    if (!InRegion(offset, size))
    {
        return FLASH_RESULT_INVALID;
    }

    if (write && !region.allow_write)
    {
        return FLASH_RESULT_DENIED;
    }

    if (FLASH_DRV_GetBusyStatus(0U) || !FLASH_GetIdleStatus(EFM))
    {
        return FLASH_RESULT_BUSY;
    }

    return FLASH_RESULT_OK;
}

bool Flash_Init(const Flash_Config *config)
{
    if (attempted || (config == NULL) || !Interrupt_CanWait() ||
        (config->base_address < FEATURE_EFM_DATA_ARRAY_START_ADDRESS) ||
        (config->base_address > FEATURE_EFM_DATA_ARRAY_END_ADDRESS) ||
        (config->size_bytes == 0U) ||
        (config->size_bytes > (FEATURE_EFM_DATA_ARRAY_END_ADDRESS - config->base_address + 1U)) ||
        ((config->base_address % FEATURE_EFM_DATA_ARRAY_SECTOR_SIZE) != 0U) ||
        ((config->size_bytes % FEATURE_EFM_DATA_ARRAY_SECTOR_SIZE) != 0U) ||
        !Clock_EnablePeripheral(CLOCK_PERIPHERAL_EFM))
    {
        return false;
    }

    flash_user_config_t sdk = {0};
    FLASH_DRV_GetDefaultConfig(&sdk);
    sdk.async = false;
    sdk.disGlobalInt = true;
    sdk.readVerify = true;

    attempted = true;

    if (FLASH_DRV_Init(0U, &sdk, &state) != STATUS_SUCCESS)
    {
        return false;
    }

    region = *config;
    ready = true;

    return true;
}

Flash_Result Flash_Read(uint32_t offset, uint8_t *data, uint32_t size)
{
    if (data == NULL)
    {
        return FLASH_RESULT_INVALID;
    }

    const Flash_Result result = AccessStatus(offset, size, false);

    if (result != FLASH_RESULT_OK)
    {
        return result;
    }

    const volatile uint8_t *const src = (const volatile uint8_t *)(uintptr_t)(region.base_address + offset);

    for (uint32_t index = 0U; index < size; ++index)
    {
        data[index] = src[index];
    }

    return FLASH_RESULT_OK;
}

Flash_Result Flash_EraseSector(uint32_t offset)
{
    const uint32_t size = FEATURE_EFM_DATA_ARRAY_SECTOR_SIZE;

    if ((offset % size) != 0U)
    {
        return FLASH_RESULT_INVALID;
    }

    const Flash_Result result = AccessStatus(offset, size, true);

    if (result != FLASH_RESULT_OK)
    {
        return result;
    }

    const uint32_t address = region.base_address + offset;

    if (FLASH_DRV_EraseSector(0U, address, size) != STATUS_SUCCESS)
    {
        return FLASH_RESULT_ERROR;
    }

    const volatile uint32_t *const dest = (const volatile uint32_t *)(uintptr_t)address;

    for (uint32_t index = 0U; index < (size / sizeof(uint32_t)); ++index)
    {
        if (dest[index] != UINT32_MAX)
        {
            return FLASH_RESULT_ERROR;
        }
    }

    return FLASH_RESULT_OK;
}

Flash_Result Flash_Program(uint32_t offset, const uint32_t *words, uint32_t word_count)
{
    if ((words == NULL) || (((uintptr_t)words % sizeof(uint32_t)) != 0U) ||
        (word_count == 0U) || (word_count > (FEATURE_EFM_DATA_ARRAY_SECTOR_SIZE / sizeof(uint32_t))) ||
        ((offset % FEATURE_EFM_WRITE_UNIT_SIZE) != 0U))
    {
        return FLASH_RESULT_INVALID;
    }

    const uint32_t size = word_count * sizeof(uint32_t);

    if (size > (FEATURE_EFM_DATA_ARRAY_SECTOR_SIZE - (offset % FEATURE_EFM_DATA_ARRAY_SECTOR_SIZE)))
    {
        return FLASH_RESULT_INVALID;
    }

    const Flash_Result result = AccessStatus(offset, size, true);

    if (result != FLASH_RESULT_OK)
    {
        return result;
    }

    /* SDK 命令执行期间从 RAM 取源数据，不接受 Flash 中的常量缓冲。 */
    const uintptr_t source = (uintptr_t)words;

    if ((source < UINT32_C(0x20000000)) || (source > UINT32_C(0x20004000) - size))
    {
        return FLASH_RESULT_INVALID;
    }

    const uint32_t address = region.base_address + offset;
    const volatile uint32_t *const dest = (const volatile uint32_t *)(uintptr_t)address;

    for (uint32_t index = 0U; index < word_count; ++index)
    {
        if (dest[index] != UINT32_MAX)
        {
            return FLASH_RESULT_NOT_ERASED;
        }
    }

    if (FLASH_DRV_Program(0U, address, size, words) != STATUS_SUCCESS)
    {
        return FLASH_RESULT_ERROR;
    }

    for (uint32_t index = 0U; index < word_count; ++index)
    {
        if (dest[index] != words[index])
        {
            return FLASH_RESULT_ERROR;
        }
    }

    return FLASH_RESULT_OK;
}
