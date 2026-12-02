/*
 * Copyright 2020-2022 Yuntu Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*!
 * @file divsqrt_driver.c
 * @version 1.5.0
 */

 #include "divsqrt_driver.h"
/*******************************************************************************
 * Code
 ******************************************************************************/

/*!
 * @brief Performs a hardware division and returns the remainder.
 */
int32_t DIVSQRT_GetDivideRemainder(DIVSQRT_Type *base, int32_t dividend, int32_t divisor, bool isUnsigned)
{
    uint32_t temp = 0;

    temp = base->CSR;
    temp &= ~(DIVSQRT_CSR_USGN_MASK | DIVSQRT_CSR_REM_MASK);
    /* Prepare setting for calculation */
    temp |= isUnsigned ? (DIVSQRT_CSR_USGN_MASK | DIVSQRT_CSR_REM_MASK) : DIVSQRT_CSR_REM_MASK;
    /* Write setting to CSR register */
    base->CSR = temp;
    /* Write dividend to DEND register */
    base->DEND = (uint32_t) dividend;
    /* Write divisor to DSOR register and start calculation if Fast-Start is enabled */
    base->DSOR = (uint32_t) divisor;
    /* Start calculation by writing 1 to SRT bit in case Fast-Start is disabled */
    base->CSR |= DIVSQRT_CSR_SRT_MASK;
    /* Return remainder, if divide-by-zero is enabled and occurred, reading from
    * RES result is error terminated */
    return (int32_t) base->RES;
}

/*!
 * @brief Performs a hardware division and returns the quotient.
 */
int32_t DIVSQRT_GetDivideQuotient(DIVSQRT_Type *base, int32_t dividend, int32_t divisor, bool isUnsigned)
{
    uint32_t temp = 0;

    temp = base->CSR;
    temp &= ~(DIVSQRT_CSR_USGN_MASK | DIVSQRT_CSR_REM_MASK);
    /* Prepare setting for calculation */
    temp |= isUnsigned ? DIVSQRT_CSR_USGN_MASK: 0u;
    /* Write setting mode to CSR register */
    base->CSR = temp;
    /* Write dividend to DEND register */
    base->DEND = (uint32_t) dividend;
    /* Write divisor to DSOR register and start calculation when Fast-Start is enabled */
    base->DSOR = (uint32_t) divisor;
    /* Start calculation by writing 1 to SRT bit in case Fast-Start is disabled */
    base->CSR |= DIVSQRT_CSR_SRT_MASK;
    /* Return quotient, if divide-by-zero is enabled and occurred, reading from
    * RES result is error terminated */
    return (int32_t) base->RES;
}

/*!
 * @brief Performs a hardware square root operation.
 */
uint16_t DIVSQRT_Sqrt(DIVSQRT_Type *base, uint32_t radicand)
{
    /* Write radicand to RCND register , and start calculation */
    base->RCND = radicand;
    /* Return result */
    return (uint16_t)base->RES;
}
