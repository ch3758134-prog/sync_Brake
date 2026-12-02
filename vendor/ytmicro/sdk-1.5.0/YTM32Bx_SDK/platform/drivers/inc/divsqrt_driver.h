/*
 * Copyright 2020-2022 Yuntu Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*!
 * @file divsqrt_driver.h
 * @version 1.5.0
 */

#ifndef DIVSQRT_DRIVER_H
#define DIVSQRT_DRIVER_H

#include <stddef.h>
#include "device_registers.h"
#include "status.h"

/*!
 * @defgroup divsqrt_driver DIVSQRT Driver
 * @ingroup platform_drivers
 * @details This section describes the programming interface of the DIVSQRT driver.
 * @{
 */
/*******************************************************************************
 * Definitions
 ******************************************************************************/

/*! @brief DIVSQRT execution status */
typedef enum
{
    DIVSQRT_IdleSquareRoot = 0x01U,    /*!< DIVSQRT is idle; the last calculation was a square root */
    DIVSQRT_IdleDivide = 0x02U,    /*!< DIVSQRT is idle; the last calculation was division */
    DIVSQRT_BusySquareRoot = 0x05U,    /*!< DIVSQRT is busy processing a square root calculation */
    DIVSQRT_BusyDivide = 0x06U     /*!< DIVSQRT is busy processing a division calculation */
} dvsq_execution_status_t;

/*! @brief DIVSQRT divide fast start select */
typedef enum
{
    DIVSQRT_EnableFastStart = 0U,     /*!< Division operation is initiated by a write to the DSOR register */
    DIVSQRT_DisableFastStart = 1U      /*!< Division operation is initiated by a write to CSR[SRT] = 1; normal start instead fast start */
} dvsq_fast_start_select_t;

/*******************************************************************************
 * API
 ******************************************************************************/

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/*!
 * @name DIVSQRT functional Operation
 * @{
 */

/*!
 * @brief Performs a hardware division and returns the remainder.
 *
 * Configures the DIVSQRT peripheral for the requested signedness, writes the
 * dividend and divisor registers, triggers the calculation, and reads the
 * remainder from the RES register.
 *
 * @param[in]  base        DIVSQRT peripheral base address.
 * @param[in]  dividend    Dividend value.
 * @param[in]  divisor     Divisor value.
 * @param[in]  isUnsigned  Signedness mode:
 *                          - true  : unsigned division
 *                          - false : signed division
 * @return Remainder of the division (dividend % divisor).
 * @note If divide-by-zero exception is enabled (via DIVSQRT_SetDivideByZeroConfig())
 *       and the divisor is zero, the read of the RES register is error-terminated.
 */
int32_t DIVSQRT_GetDivideRemainder(DIVSQRT_Type *base, int32_t dividend, int32_t divisor, bool isUnsigned);

/*!
 * @brief Performs a hardware division and returns the quotient.
 *
 * Configures the DIVSQRT peripheral for the requested signedness, writes the
 * dividend and divisor registers, triggers the calculation, and reads the
 * quotient from the RES register.
 *
 * @param[in]  base        DIVSQRT peripheral base address.
 * @param[in]  dividend    Dividend value.
 * @param[in]  divisor     Divisor value.
 * @param[in]  isUnsigned  Signedness mode:
 *                          - true  : unsigned division
 *                          - false : signed division
 * @return Quotient of the division (dividend / divisor).
 * @note If divide-by-zero exception is enabled (via DIVSQRT_SetDivideByZeroConfig())
 *       and the divisor is zero, the read of the RES register is error-terminated.
 */
int32_t DIVSQRT_GetDivideQuotient(DIVSQRT_Type *base, int32_t dividend, int32_t divisor, bool isUnsigned);

/*!
 * @brief Performs a hardware square root operation.
 *
 * Writes the radicand to the RCND register (which also triggers the
 * calculation) and returns the integer square root result from the RES register.
 *
 * @param[in]  base      DIVSQRT peripheral base address.
 * @param[in]  radicand  32-bit unsigned input value for the square root.
 * @return 16-bit unsigned integer square root of the radicand (floor(sqrt(radicand))).
 */
uint16_t DIVSQRT_Sqrt(DIVSQRT_Type *base, uint32_t radicand);

/* @} */

/*!
 * @name DIVSQRT status Operation
 * @{
 */

/*!
 * @brief Gets the DIVSQRT execution status.
 *
 * Reads the combined CSR[BUSY, DIV, SQRT] bit fields to determine whether
 * the peripheral is currently busy and which operation type is active or
 * was last performed.
 *
 * @param[in]  base  DIVSQRT peripheral base address.
 * @return Current execution status as a dvsq_execution_status_t value.
 */
static inline dvsq_execution_status_t DIVSQRT_GetExecutionStatus(const DIVSQRT_Type *const base)
{
    uint8_t status = (uint8_t)(base->CSR >> DIVSQRT_CSR_SQRT_SHIFT);
    return (status == 0x1U) ? DIVSQRT_IdleSquareRoot : 
           ((status == 0x2U) ? DIVSQRT_IdleDivide :
           ((status == 0x5U) ? DIVSQRT_BusySquareRoot : DIVSQRT_BusyDivide));
}

/*!
 * @brief Configures the DIVSQRT division fast-start mode.
 *
 * The DIVSQRT supports two mechanisms for initiating a division operation:
 * - **Fast start** (default, DIVSQRT_EnableFastStart): division begins
 *   automatically as soon as the DSOR register is written.
 * - **Normal start** (DIVSQRT_DisableFastStart): division begins only after
 *   a write to CSR[SRT] = 1.
 *
 * @param[in]  base   DIVSQRT peripheral base address.
 * @param[in]  mode   Fast-start selection:
 *                     - DIVSQRT_EnableFastStart  : fast start (write DSOR triggers division)
 *                     - DIVSQRT_DisableFastStart : normal start (write CSR[SRT] triggers division)
 */
static inline void DIVSQRT_SetFastStartConfig(DIVSQRT_Type *base, dvsq_fast_start_select_t mode)
{
    if (mode == DIVSQRT_DisableFastStart)
    {
        base->CSR |= DIVSQRT_CSR_DFS_MASK;
    } else
    {
        base->CSR &= ~DIVSQRT_CSR_DFS_MASK;
    }
}

/*!
 * @brief Configures the DIVSQRT divide-by-zero exception mode.
 *
 * When both CSR[DZ] and CSR[DZE] are set, a subsequent read of the RES
 * register is error-terminated to signal the processor of the attempted
 * divide-by-zero. When disabled, the register contents are returned normally.
 *
 * @param[in]  base          DIVSQRT peripheral base address.
 * @param[in]  isDivByZero   Divide-by-zero exception enable:
 *                            - true  : enable divide-by-zero error termination
 *                            - false : disable (return register contents on divide-by-zero)
 */
static inline void DIVSQRT_SetDivideByZeroConfig(DIVSQRT_Type *base, bool isDivByZero)
{
    if (isDivByZero)
    {
        base->CSR |= DIVSQRT_CSR_DZE_MASK;
    } else
    {
        base->CSR &= ~DIVSQRT_CSR_DZE_MASK;
    }
}

/* @} */

#if defined(__cplusplus)
}

#endif /* __cplusplus */

/*! @}*/

#endif /* DIVSQRT_DRIVER_H */
/*******************************************************************************
 * EOF
 ******************************************************************************/
