/**
 * @file parameter_store.h
 * @brief 双记录参数持久化事务，与具体 Flash 地址、SDK 及擦写时序解耦。
 */
#ifndef BSW_PARAMETER_STORE_H
#define BSW_PARAMETER_STORE_H

#include <stdbool.h>
#include <stdint.h>

#define PARAMETER_STORE_WORDS (8U)

typedef struct
{
    uint32_t profile_id;
    uint8_t weight_id;
    uint8_t level;
} ParameterStore_Value;

/* 两个逻辑槽必须位于独立擦除单元；按逻辑32位字读写。
 * read 返回完整记录；program 只写已擦除字，失败可能部分写入。
 * 后端必须保序、同步完成并遵循物理写入粒度；不得在 ISR 调用。
 */
typedef struct
{
    void *context;
    bool (*read)(void *context, uint8_t slot, uint32_t words[PARAMETER_STORE_WORDS]);
    bool (*erase)(void *context, uint8_t slot);
    bool (*program)(void *context, uint8_t slot, uint8_t offset, const uint32_t *words, uint8_t count);
} ParameterStore_Backend;

typedef enum
{
    PARAMETER_STORE_OK,
    PARAMETER_STORE_EMPTY,
    PARAMETER_STORE_RECOVERED,
    PARAMETER_STORE_CORRUPT,
    PARAMETER_STORE_INCOMPATIBLE,
    PARAMETER_STORE_IO_ERROR,
    PARAMETER_STORE_DENIED,
    PARAMETER_STORE_INVALID
} ParameterStore_Result;

/** @brief 读最新已提交记录；OK/RECOVERED 才写 out，后者表示另一槽损坏。
 * @note 不修复、不擦写；当前产品参数范围由 ASW 另行校验。
 */
ParameterStore_Result ParameterStore_Load(const ParameterStore_Backend *backend, uint32_t profile_id,
                                          ParameterStore_Value *out);

/** @brief 写另一槽、回读、最后提交标志，再回读；相同内容不重复擦写。
 * @note 仅在独立维护许可下调用。损坏且无有效记录、版本不兼容、IO错误时拒绝覆盖。
 *       返回错误不保证新记录未提交，调用方应重新 Load 确认。
 */
ParameterStore_Result ParameterStore_Save(const ParameterStore_Backend *backend, uint32_t profile_id,
                                          const ParameterStore_Value *value, bool maintenance_allowed);

#endif /* BSW_PARAMETER_STORE_H */
