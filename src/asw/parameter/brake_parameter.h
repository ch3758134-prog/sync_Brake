/**
 * @file brake_parameter.h
 * @brief 统一用户参数合同，不依赖 HMI、存储介质或控制算法。
 */
#ifndef ASW_BRAKE_PARAMETER_H
#define ASW_BRAKE_PARAMETER_H

#include <stdbool.h>
#include <stdint.h>

#define BRAKE_LEVEL_DEFAULT (5U)

typedef struct
{
    uint32_t profile_id;  /* 标定表语义版本，非零；变化后旧重量档不得直接复用。 */
    uint8_t weight_count;
} BrakeParameter_Profile;

typedef struct
{
    uint8_t weight_id;   /* 1..weight_count；0 表示尚未配置。 */
    uint8_t level;       /* 1..10；不是输出百分比。 */
} BrakeParameter_Value;

/** @brief 建立未配置值，默认等级5，不自动选重量档。 */
BrakeParameter_Value BrakeParameter_Default(void);

/** @brief 检查完整配置是否与当前产品参数表相容。 */
bool BrakeParameter_IsValid(const BrakeParameter_Profile *profile, const BrakeParameter_Value *value);

/** @brief 在明确配置许可下提交完整候选；拒绝时不修改当前值。
 * @note 调用者必须独立判断配置许可；不得从加速度稳定推断停车。
 *       切换重量档后的等级由候选明确提供，本模块不隐式改变等级。
 */
bool BrakeParameter_Apply(const BrakeParameter_Profile *profile, BrakeParameter_Value *current,
                          const BrakeParameter_Value *candidate, bool configuration_allowed);

#endif /* ASW_BRAKE_PARAMETER_H */
