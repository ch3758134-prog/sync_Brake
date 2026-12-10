/**
 * @file parameter_store.c
 * @brief 双槽记录、CRC32、序号选择及最后提交字；不直接访问硬件。
 */

#include "parameter_store.h"

#include <stddef.h>
#include <string.h>

#define RECORD_MAGIC   UINT32_C(0x42535031)
#define RECORD_VERSION UINT32_C(1)
#define RECORD_COMMIT  UINT32_C(0x434F4D54)
#define CRC_POLY       UINT32_C(0xEDB88320)
#define HALF_SEQUENCE  UINT32_C(0x80000000)

typedef enum
{
    SLOT_EMPTY,
    SLOT_VALID,
    SLOT_CORRUPT,
    SLOT_INCOMPATIBLE
} Slot_Quality;

typedef struct
{
    uint32_t words[PARAMETER_STORE_WORDS];
    Slot_Quality quality;
} Slot;

static bool ValidBackend(const ParameterStore_Backend *backend)
{
    return (backend != NULL) && (backend->read != NULL);
}

/* CRC-32/ISO-HDLC；固定低字节先行，不依赖结构体布局或 MCU 字节序。 */
static uint32_t RecordCrc(const uint32_t *words)
{
    uint32_t crc = UINT32_MAX;

    for (uint8_t index = 0U; index < 6U; ++index)
    {
        uint32_t word = words[index];

        for (uint8_t byte = 0U; byte < 4U; ++byte)
        {
            crc ^= word & 0xFFU;
            word >>= 8U;

            for (uint8_t bit = 0U; bit < 8U; ++bit)
            {
                crc = (crc >> 1U) ^ (((crc & 1U) != 0U) ? CRC_POLY : 0U);
            }
        }
    }

    return ~crc;
}

static bool ValidValue(uint32_t profile_id, const ParameterStore_Value *value)
{
    return (value != NULL) && (profile_id != 0U) && (value->profile_id == profile_id) &&
           (value->weight_id != 0U) && (value->level >= 1U) && (value->level <= 10U);
}

static Slot_Quality Classify(const uint32_t *words, uint32_t profile_id)
{
    bool empty = true;

    for (uint8_t index = 0U; index < PARAMETER_STORE_WORDS; ++index)
    {
        empty = empty && (words[index] == UINT32_MAX);
    }

    if (empty)
    {
        return SLOT_EMPTY;
    }

    if ((words[0] != RECORD_MAGIC) || (words[7] != RECORD_COMMIT) || (words[6] != RecordCrc(words)))
    {
        return SLOT_CORRUPT;
    }

    if ((words[1] != RECORD_VERSION) || (words[3] != profile_id))
    {
        return SLOT_INCOMPATIBLE;
    }

    const ParameterStore_Value value = {words[3], (uint8_t)words[4], (uint8_t)(words[4] >> 8U)};

    if ((words[5] != 0U) || ((words[4] >> 16U) != 0U) || !ValidValue(profile_id, &value))
    {
        return SLOT_CORRUPT;
    }

    return SLOT_VALID;
}

/* 只在两槽均读取成功后决定最新记录，避免把通信错误误作空白槽。 */
static ParameterStore_Result Scan(const ParameterStore_Backend *backend, uint32_t profile_id,
                                  Slot slots[2], uint8_t *latest)
{
    for (uint8_t index = 0U; index < 2U; ++index)
    {
        if (!backend->read(backend->context, index, slots[index].words))
        {
            return PARAMETER_STORE_IO_ERROR;
        }

        slots[index].quality = Classify(slots[index].words, profile_id);
    }

    if ((slots[0].quality == SLOT_INCOMPATIBLE) || (slots[1].quality == SLOT_INCOMPATIBLE))
    {
        return PARAMETER_STORE_INCOMPATIBLE;
    }

    const bool first = slots[0].quality == SLOT_VALID;
    const bool second = slots[1].quality == SLOT_VALID;

    if (first && second)
    {
        const uint32_t delta = slots[1].words[2] - slots[0].words[2];

        if ((delta == HALF_SEQUENCE) ||
            ((delta == 0U) && (memcmp(slots[0].words, slots[1].words, sizeof(slots[0].words)) != 0)))
        {
            return PARAMETER_STORE_CORRUPT;
        }

        *latest = ((delta != 0U) && (delta < HALF_SEQUENCE)) ? 1U : 0U;
        return PARAMETER_STORE_OK;
    }

    if (first || second)
    {
        *latest = first ? 0U : 1U;
        return (slots[1U - *latest].quality == SLOT_EMPTY) ? PARAMETER_STORE_OK : PARAMETER_STORE_RECOVERED;
    }

    return ((slots[0].quality == SLOT_EMPTY) && (slots[1].quality == SLOT_EMPTY)) ?
            PARAMETER_STORE_EMPTY : PARAMETER_STORE_CORRUPT;
}

ParameterStore_Result ParameterStore_Load(const ParameterStore_Backend *backend, uint32_t profile_id,
                                          ParameterStore_Value *out)
{
    if (!ValidBackend(backend) || (profile_id == 0U) || (out == NULL))
    {
        return PARAMETER_STORE_INVALID;
    }

    Slot slots[2];
    uint8_t latest = 0U;
    const ParameterStore_Result result = Scan(backend, profile_id, slots, &latest);

    if ((result == PARAMETER_STORE_OK) || (result == PARAMETER_STORE_RECOVERED))
    {
        const uint32_t *words = slots[latest].words;
        const ParameterStore_Value value = {words[3], (uint8_t)words[4], (uint8_t)(words[4] >> 8U)};
        *out = value;
    }

    return result;
}

ParameterStore_Result ParameterStore_Save(const ParameterStore_Backend *backend, uint32_t profile_id,
                                          const ParameterStore_Value *value, bool maintenance_allowed)
{
    if (!ValidBackend(backend) || (backend->erase == NULL) || (backend->program == NULL) ||
        !ValidValue(profile_id, value))
    {
        return PARAMETER_STORE_INVALID;
    }

    if (!maintenance_allowed)
    {
        return PARAMETER_STORE_DENIED;
    }

    Slot slots[2];
    uint8_t latest = 0U;
    const ParameterStore_Result result = Scan(backend, profile_id, slots, &latest);

    if ((result != PARAMETER_STORE_OK) && (result != PARAMETER_STORE_RECOVERED) &&
        (result != PARAMETER_STORE_EMPTY))
    {
        return result;
    }

    const uint32_t payload = (uint32_t)value->weight_id | ((uint32_t)value->level << 8U);
    const bool first = result == PARAMETER_STORE_EMPTY;

    if (!first && (slots[latest].words[4] == payload))
    {
        return result;
    }

    const uint8_t target = first ? 0U : (uint8_t)(1U - latest);
    const uint32_t sequence = first ? 0U : slots[latest].words[2] + 1U;
    uint32_t words[PARAMETER_STORE_WORDS] =
    {
        RECORD_MAGIC, RECORD_VERSION, sequence, profile_id, payload, 0U, 0U, RECORD_COMMIT
    };
    words[6] = RecordCrc(words);
    uint32_t observed[PARAMETER_STORE_WORDS];

    if (!backend->erase(backend->context, target) ||
        !backend->program(backend->context, target, 0U, words, 7U) ||
        !backend->read(backend->context, target, observed) ||
        (memcmp(observed, words, 7U * sizeof(uint32_t)) != 0) || (observed[7] != UINT32_MAX))
    {
        return PARAMETER_STORE_IO_ERROR;
    }

    /* 最后独立写提交字；旧有效槽在整个过程中不擦除。 */
    if (!backend->program(backend->context, target, 7U, &words[7], 1U) ||
        !backend->read(backend->context, target, observed) ||
        (memcmp(observed, words, sizeof(words)) != 0))
    {
        return PARAMETER_STORE_IO_ERROR;
    }

    return PARAMETER_STORE_OK;
}
