/*
 * Copyright 2020-2022 Yuntu Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*!
 * @file lin_driver.c
 *
 * @brief LIN Driver abstraction layer implementation.
 *
 * Each function in this file delegates to the corresponding LIN_UART_DRV_*
 * routine when UART instances are available. This indirection layer allows
 * future support for alternative LIN hardware back-ends without changing
 * the public API.
 */

/*******************************************************************************
 * Includes
 ******************************************************************************/
#include "lin_driver.h"

#if (UART_INSTANCE_COUNT > 0U)
#include "lin_uart_driver.h"
#endif

/*******************************************************************************
 * Initialization & De-initialization
 ******************************************************************************/

/*!
 * @brief Initialize the LIN driver with application-provided configuration.
 */
status_t LIN_DRV_Init(uint32_t instance,
                      lin_user_config_t *linUserConfig,
                      lin_state_t *linCurrentState)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_Init(instance, linUserConfig, linCurrentState);
#endif

    return retVal;
}

/*!
 * @brief De-initialize the LIN driver, releasing all resources.
 */
void LIN_DRV_Deinit(uint32_t instance)
{
#if (UART_INSTANCE_COUNT > 0U)
    LIN_UART_DRV_Deinit(instance);
#endif
}

/*!
 * @brief Populate a configuration structure with default LIN parameters.
 */
void LIN_DRV_GetDefaultConfig(bool isMaster,
                              lin_user_config_t *linUserConfig)
{
#if (UART_INSTANCE_COUNT > 0U)
    LIN_UART_DRV_GetDefaultConfig(isMaster, linUserConfig);
#endif
}

/*******************************************************************************
 * Callback Management
 ******************************************************************************/

/*!
 * @brief Install or replace the LIN event callback function.
 */
lin_callback_t LIN_DRV_InstallCallback(uint32_t instance,
                                       lin_callback_t function)
{
    lin_callback_t retVal = NULL;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_InstallCallback(instance, function);
#endif

    return retVal;
}

/*******************************************************************************
 * Frame Data Transmission
 ******************************************************************************/

/*!
 * @brief Send frame response data with automatic checksum (blocking).
 */
status_t LIN_DRV_SendFrameDataBlocking(uint32_t instance,
                                       const uint8_t *txBuff,
                                       uint8_t txSize,
                                       uint32_t timeoutMSec)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_SendFrameDataBlocking(instance, txBuff, txSize, timeoutMSec);
#endif

    return retVal;
}

/*!
 * @brief Send frame response data with automatic checksum (non-blocking).
 */
status_t LIN_DRV_SendFrameData(uint32_t instance,
                               const uint8_t *txBuff,
                               uint8_t txSize)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_SendFrameData(instance, txBuff, txSize);
#endif

    return retVal;
}

/*!
 * @brief Query the status of a non-blocking frame data transmission.
 */
status_t LIN_DRV_GetTransmitStatus(uint32_t instance,
                                   uint8_t *bytesRemaining)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_GetTransmitStatus(instance, bytesRemaining);
#endif

    return retVal;
}

/*******************************************************************************
 * Frame Data Reception
 ******************************************************************************/

/*!
 * @brief Receive frame response data with checksum verification (blocking).
 */
status_t LIN_DRV_ReceiveFrameDataBlocking(uint32_t instance,
                                          uint8_t *rxBuff,
                                          uint8_t rxSize,
                                          uint32_t timeoutMSec)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_RecvFrmDataBlocking(instance, rxBuff, rxSize, timeoutMSec);
#endif

    return retVal;
}

/*!
 * @brief Receive frame response data with checksum verification (non-blocking).
 */
status_t LIN_DRV_ReceiveFrameData(uint32_t instance,
                                  uint8_t *rxBuff,
                                  uint8_t rxSize)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_RecvFrmData(instance, rxBuff, rxSize);
#endif

    return retVal;
}

/*!
 * @brief Query the status of a non-blocking frame data reception.
 */
status_t LIN_DRV_GetReceiveStatus(uint32_t instance,
                                  uint8_t *bytesRemaining)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_GetReceiveStatus(instance, bytesRemaining);
#endif

    return retVal;
}

/*******************************************************************************
 * Transfer Control
 ******************************************************************************/

/*!
 * @brief Abort an ongoing non-blocking transmission or reception.
 */
status_t LIN_DRV_AbortTransferData(uint32_t instance)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_AbortTransferData(instance);
#endif

    return retVal;
}

/*******************************************************************************
 * Frame Header (Master Only)
 ******************************************************************************/

/*!
 * @brief Send a LIN frame header on the bus (Master only, non-blocking).
 */
status_t LIN_DRV_MasterSendHeader(uint32_t instance,
                                  uint8_t id)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_MasterSendHeader(instance, id);
#endif

    return retVal;
}

/*******************************************************************************
 * Node State & Power Management
 ******************************************************************************/

/*!
 * @brief Transition the LIN node into sleep mode.
 */
status_t LIN_DRV_GoToSleepMode(uint32_t instance)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_GoToSleepMode(instance);
#endif

    return retVal;
}

/*!
 * @brief Transition the LIN node into idle state.
 */
status_t LIN_DRV_GotoIdleState(uint32_t instance)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_GotoIdleState(instance);
#endif

    return retVal;
}

/*!
 * @brief Send a wakeup signal on the LIN bus.
 */
status_t LIN_DRV_SendWakeupSignal(uint32_t instance)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_SendWakeupSignal(instance);
#endif

    return retVal;
}

/*!
 * @brief Retrieve the current LIN node state.
 */
lin_node_state_t LIN_DRV_GetCurrentNodeState(uint32_t instance)
{
    lin_node_state_t retVal = LIN_NODE_STATE_UNINIT;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_GetCurrentNodeState(instance);
#endif

    return retVal;
}

/*******************************************************************************
 * Timeout Management
 ******************************************************************************/

/*!
 * @brief Timer tick handler for non-blocking transfer timeout detection.
 */
void LIN_DRV_TimeoutService(uint32_t instance)
{
#if (UART_INSTANCE_COUNT > 0U)
    LIN_UART_DRV_TimeoutService(instance);
#endif
}

/*!
 * @brief Set the timeout counter for non-blocking transfer timeout detection.
 */
void LIN_DRV_SetTimeoutCounter(uint32_t instance,
                               uint32_t timeoutValue)
{
#if (UART_INSTANCE_COUNT > 0U)
    LIN_UART_DRV_SetTimeoutCounter(instance, timeoutValue);
#endif
}

/*******************************************************************************
 * Interrupt Management
 ******************************************************************************/

/*!
 * @brief Enable LIN hardware interrupts.
 */
status_t LIN_DRV_EnableIRQ(uint32_t instance)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_EnableIRQ(instance);
#endif

    return retVal;
}

/*!
 * @brief Disable LIN hardware interrupts.
 */
status_t LIN_DRV_DisableIRQ(uint32_t instance)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_DisableIRQ(instance);
#endif

    return retVal;
}

/*!
 * @brief LIN interrupt request handler.
 */
void LIN_DRV_IRQHandler(uint32_t instance)
{
#if (UART_INSTANCE_COUNT > 0U)
    LIN_UART_DRV_IRQHandler(instance);
#endif
}

/*******************************************************************************
 * Autobaud
 ******************************************************************************/

/*!
 * @brief Capture sync byte timing for automatic baud rate detection.
 */
status_t LIN_DRV_AutoBaudCapture(uint32_t instance)
{
    status_t retVal = STATUS_UNSUPPORTED;

#if (UART_INSTANCE_COUNT > 0U)
    retVal = LIN_UART_DRV_AutoBaudCapture(instance);
#endif

    return retVal;
}

/*******************************************************************************
 * EOF
 ******************************************************************************/
