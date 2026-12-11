/**
 * @file study_profile.h
 * @brief R05独立档级标定试验表；禁止作为产品标定。
 */
#ifndef VALIDATION_STUDY_PROFILE_H
#define VALIDATION_STUDY_PROFILE_H

#include "proportional_candidate.h"

#define STUDY_PROFILE_ID UINT32_C(0x52303501)

/** @brief 仅解析隔离研究表；拒绝时不修改输出。 */
bool StudyProfile_Resolve(uint32_t id, BrakeParameter_Value parameter, Proportional_Config *out);

#endif /* VALIDATION_STUDY_PROFILE_H */
