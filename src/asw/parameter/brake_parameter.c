/**
 * @file brake_parameter.c
 * @brief 用户参数默认、校验与原子式 RAM 提交。
 */

#include "brake_parameter.h"

#include <stddef.h>

BrakeParameter_Value BrakeParameter_Default(void)
{
    const BrakeParameter_Value value = {0U, BRAKE_LEVEL_DEFAULT};
    return value;
}

bool BrakeParameter_IsValid(const BrakeParameter_Profile *profile, const BrakeParameter_Value *value)
{
    return (profile != NULL) && (value != NULL) && (profile->profile_id != 0U) &&
           (value->weight_id != 0U) && (value->weight_id <= profile->weight_count) &&
           (value->level >= 1U) && (value->level <= 10U);
}

bool BrakeParameter_Apply(const BrakeParameter_Profile *profile, BrakeParameter_Value *current,
                          const BrakeParameter_Value *candidate, bool configuration_allowed)
{
    if (!configuration_allowed || (current == NULL) || !BrakeParameter_IsValid(profile, candidate))
    {
        return false;
    }

    *current = *candidate;
    return true;
}
