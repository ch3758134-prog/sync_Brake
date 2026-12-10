/**
 * @file parameter_flash.h
 * @brief ParameterStore 的 Data Flash 后端；不分配地址或自行开启擦写。
 */
#ifndef BSW_PARAMETER_FLASH_H
#define BSW_PARAMETER_FLASH_H

#include "parameter_store.h"

typedef struct
{
    uint32_t offset[2];  /* 相对已独占 Flash_Init 区域的两个512B扇区偏移。 */
} ParameterFlash_Context;

/** @brief 建立后端，调用方保证上下文持续有效、区域已分配且 Flash 已初始化。
 * @note 本接口不访问物理 Flash；擦写仍受 Flash 驱动及独立维护许可约束。
 *       失败不更新 backend；主循环维护场景专用。
 */
bool ParameterFlash_Bind(ParameterFlash_Context *context, ParameterStore_Backend *backend);

#endif /* BSW_PARAMETER_FLASH_H */
