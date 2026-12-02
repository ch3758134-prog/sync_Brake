/*
 * Copyright 2020-2022 Yuntu Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*!
 * @file lin_common.c
 *
 * @brief LIN protocol utility functions - parity and checksum computation.
 *
 * Provides the core LIN protocol helper routines shared by the Driver and
 * UART layers: PID parity generation/verification and frame checksum
 * calculation (classic and enhanced modes per LIN 2.x specification).
 */

/*!
 * @page misra_violations MISRA-C:2012 violations list
 *
 * PRQA S 2986 Rule 2.2: This operation is redundant. The value of the result is 
 *                       always that of the right-hand operand.
 *
 */

/*******************************************************************************
 * Includes
 ******************************************************************************/
#include "lin_driver.h"

/*******************************************************************************
 * Private Helpers
 ******************************************************************************/

/*!
 * @brief Extract a single bit from a byte.
 *
 * @param[in] A  Source byte.
 * @param[in] B  Bit position (0 = LSB, 7 = MSB).
 * @return The bit value (0 or 1) at position @a B.
 */
static inline uint8_t BIT(uint8_t A,
                          uint8_t B)
{
    return (uint8_t) ((A >> B) & 0x01U);
}

/*******************************************************************************
 * Protocol Utilities
 ******************************************************************************/

/*!
 * @brief Compute or verify the parity bits of a LIN identifier.
 */
uint8_t LIN_DRV_ProcessParity(uint8_t PID,
                              uint8_t typeAction)
{
    uint8_t parity;
    uint8_t retVal;

    parity = (uint8_t) (((0xFFU & (BIT(PID, 0U) ^ BIT(PID, 1U) ^ BIT(PID, 2U) ^ BIT(PID, 4U))) << 6U) | /*PRQA S 2986*/
                        ((0xFFU ^ (BIT(PID, 1U) ^ BIT(PID, 3U) ^ BIT(PID, 4U) ^ BIT(PID, 5U))) << 7U)); /*PRQA S 2986*/

    /* Check if action is checking parity bits */
    if (CHECK_PARITY == typeAction)
    {
        /* If parity bits are incorrect */
        if ((PID & 0xC0U) != parity)
        {
            /* Return 0xFF if parity bits are incorrect */
            retVal = 0xFFU;
        }
            /* If parity bits are correct */
        else
        {
            /* Return ID if parity bits are correct */
            retVal = (uint8_t) (PID & 0x3FU);
        }
    }
        /* If action is making parity bits */
    else
    {
        /* Return PID in case of making parity bits */
        retVal = (uint8_t) (PID | parity);
    }

    return retVal;
}

/*!
 * @brief Compute the checksum byte for a LIN frame.
 */
uint8_t LIN_DRV_MakeChecksumByte(const uint8_t *buffer,
                                 uint8_t sizeBuffer,
                                 uint8_t PID)
{
    uint8_t length;
    uint16_t checksum = 0U;
    const uint8_t* temp;

    /* For PID is 0x3C (ID 0x3C) or 0x7D (ID 0x3D) or 0xFE (ID 0x3E) or 0xBF (ID 0x3F)
     * apply classic checksum and apply enhanced checksum for other PID */
    if ((0x3CU != PID) && (0x7DU != PID) && (0xFEU != PID) && (0xBFU != PID))
    {
        /* For PID other than 0x3C, 0x7D, 0xFE and 0xBF: Add PID in checksum calculation */
        checksum = PID;
    } else
    {
        /* For 0x3C, 0x7D, 0xFE and 0xBF: Do not add PID in checksum calculation */
        checksum = 0U;
    }

    temp = buffer;
    for (length = sizeBuffer; 0U < length; length--)
    {
        checksum += *temp;
        temp++;
        /* Deal with the carry */
        if (checksum > 0xFFU)
        {
            checksum -= 0xFFU;
        }
    }

    /* Return reversed checksum */
    return (uint8_t) (~checksum);
}

/*******************************************************************************
 * EOF
 ******************************************************************************/
