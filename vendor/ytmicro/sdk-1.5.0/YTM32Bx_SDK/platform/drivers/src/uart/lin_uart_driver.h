/*
 * Copyright 2020-2022 Yuntu Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*!
 * @file lin_uart_driver.h
 *
 * @brief LIN over UART low-level driver interface.
 *
 * This header provides the UART hardware-level implementation for the LIN
 * protocol driver. It contains inline register accessors for LIN-specific
 * UART features (break character, Rx polarity) and the full set of
 * LIN_UART_DRV_* functions that are called by the upper LIN Driver layer.
 *
 * @note This is an internal header. Application code should use the
 *       LIN_DRV_* API declared in lin_driver.h.
 */

#ifndef LIN_UART_DRIVER_H
#define LIN_UART_DRIVER_H

/*******************************************************************************
 * Includes
 ******************************************************************************/
#include "uart_hw_access.h"
#include "clock_manager.h"
#include "lin_driver.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/

#ifdef UART_ERR_IRQS
/*! @brief Table to save UART_ERR IRQ enumeration numbers defined in the device header file */
extern const IRQn_Type g_linUartErrIrqId[UART_INSTANCE_COUNT];
#endif

/* Accept Master baudrate deviation from the slave baudrate to be 2% */
#define AUTOBAUD_BAUDRATE_TOLERANCE (uint32_t)2U
#define BIT_RATE_TOLERANCE_UNSYNC   (uint32_t)14U
/* calculate range of one bit time with baudrate 19200 by formula {1000000/19200*(100 + AUTOBAUD_BAUDRATE_TOLERANCE))/100} */
#define BIT_DURATION_MAX_19200      (uint32_t)(100000U * (100U + AUTOBAUD_BAUDRATE_TOLERANCE) / 192U)
#define BIT_DURATION_MIN_19200      (uint32_t)(100000U * (100U - AUTOBAUD_BAUDRATE_TOLERANCE) / 192U)
/* calculate range of one bit time with baudrate 14400 by formula {1000000/14400*(100 + AUTOBAUD_BAUDRATE_TOLERANCE))/100} */
#define BIT_DURATION_MAX_14400      (uint32_t)(100000U * (100U + AUTOBAUD_BAUDRATE_TOLERANCE) / 144U)
#define BIT_DURATION_MIN_14400      (uint32_t)(100000U * (100U - AUTOBAUD_BAUDRATE_TOLERANCE) / 144U)
/* calculate range of one bit time with baudrate 9600 by formula {1000000/9600*(100 + AUTOBAUD_BAUDRATE_TOLERANCE))/100} */
#define BIT_DURATION_MAX_9600       (uint32_t)(100000U * (100U + AUTOBAUD_BAUDRATE_TOLERANCE) / 96U)
#define BIT_DURATION_MIN_9600       (uint32_t)(100000U * (100U - AUTOBAUD_BAUDRATE_TOLERANCE) / 96U)
/* calculate range of one bit time with baudrate 4800 by formula {1000000/4800*(100 + AUTOBAUD_BAUDRATE_TOLERANCE))/100} */
#define BIT_DURATION_MAX_4800       (uint32_t)(100000U * (100U + AUTOBAUD_BAUDRATE_TOLERANCE) / 48U)
#define BIT_DURATION_MIN_4800       (uint32_t)(100000U * (100U - AUTOBAUD_BAUDRATE_TOLERANCE) / 48U)
/* calculate range of one bit time with baudrate 2400 by formula {1000000/2400*(100 + AUTOBAUD_BAUDRATE_TOLERANCE))/100} */
#define BIT_DURATION_MAX_2400       (uint32_t)(100000U * (100U + AUTOBAUD_BAUDRATE_TOLERANCE) / 24U)
#define BIT_DURATION_MIN_2400       (uint32_t)(100000U * (100U - AUTOBAUD_BAUDRATE_TOLERANCE) / 24U)

/* calculate range of two bit time with baudrate 19200 */
#define TWO_BIT_DURATION_MAX_19200 (2U * BIT_DURATION_MAX_19200)
#define TWO_BIT_DURATION_MIN_19200 (2U * BIT_DURATION_MIN_19200)
/* calculate range of two bit time with baudrate 14400 */
#define TWO_BIT_DURATION_MAX_14400 (2U * BIT_DURATION_MAX_14400)
#define TWO_BIT_DURATION_MIN_14400 (2U * BIT_DURATION_MIN_14400)
/* calculate range of two bit time with baudrate 9600 */
#define TWO_BIT_DURATION_MAX_9600  (2U * BIT_DURATION_MAX_9600)
#define TWO_BIT_DURATION_MIN_9600  (2U * BIT_DURATION_MIN_9600)
/* calculate range of two bit time with baudrate 4800 */
#define TWO_BIT_DURATION_MAX_4800  (2U * BIT_DURATION_MAX_4800)
#define TWO_BIT_DURATION_MIN_4800  (2U * BIT_DURATION_MIN_4800)
/* calculate range of two bit time with baudrate 2400 */
#define TWO_BIT_DURATION_MAX_2400  (2U * BIT_DURATION_MAX_2400)
#define TWO_BIT_DURATION_MIN_2400  (2U * BIT_DURATION_MIN_2400)

/* calculate range of 13 bit time minimum with baudrate 19200 for autobaud feature */
#define AUTOBAUD_BREAK_TIME_MIN    (13U * BIT_DURATION_MIN_19200)

/*******************************************************************************
 * LIN-specific UART Register Accessors
 ******************************************************************************/

/*!
 * @name LIN UART Register Accessors
 *
 * Inline functions for LIN-specific UART register fields: Rx data polarity,
 * break character transmit/detect length, and break field queuing.
 * @{
 */

/*!
 * @brief Read the Rx data polarity setting.
 *
 * @param[in] base  UART peripheral base pointer.
 * @return true if Rx data is inverted, false otherwise.
 */
static inline bool UART_GetRxDataPolarity(const UART_Type * base)
{
    return (((base->CTRL1 >> UART_CTRL1_RXINV_SHIFT) & 1U) > 0U);
}

/*!
 * @brief Set the Rx data polarity (inverted or normal).
 *
 * Used during wakeup signal detection: the driver toggles polarity to
 * measure dominant-signal duration on both rising and falling edges.
 *
 * @param[in] base      UART peripheral base pointer.
 * @param[in] polarity  true = Rx data inverted, false = normal.
 */
static inline void UART_SetRxDataPolarity(UART_Type * base, bool polarity)
{
    base->CTRL1 = (base->CTRL1 & (~UART_CTRL1_RXINV_MASK)) | \
                 ((polarity ? 1UL : 0UL) << UART_CTRL1_RXINV_SHIFT);
}

/*!
 * @brief Configure the break character transmit length.
 *
 * Sets the minimum length of break characters sent by the transmitter.
 * For LIN Master nodes, this is typically set to 13-bit minimum.
 *
 * @param[in] base    UART peripheral base pointer.
 * @param[in] length  Break character length: 0 = 10-bit minimum (default),
 *                    1 = 13-bit minimum.
 *
 * @pre The transmitter should be disabled before changing this setting.
 */
static inline void UART_SetBreakCharTransmitLength(UART_Type * base,
                                                         uart_break_char_length_t length)
{
    base->CTRL1 = (base->CTRL1 & (~UART_CTRL1_LBKSZ_MASK)) | \
                 ((uint32_t)length << UART_CTRL1_LBKSZ_SHIFT);
}

/*!
 * @brief Configure the break character detect length.
 *
 * Sets the minimum length the receiver requires to recognize a break
 * character. For LIN, 13-bit minimum is used during header reception
 * and 10-bit minimum during data phase.
 *
 * @param[in] base    UART peripheral base pointer.
 * @param[in] length  Break detect length: 0 = 10-bit minimum (default),
 *                    1 = 13-bit minimum.
 */
static inline void UART_SetBreakCharDetectLength(UART_Type * base,
                                                       uart_break_char_length_t length)
{
    base->CTRL1 = (base->CTRL1 & (~UART_CTRL1_LBKDEN_MASK)) | \
                 ((uint32_t)length << UART_CTRL1_LBKDEN_SHIFT);
}

/*!
 * @brief Queue a break field for transmission.
 *
 * Writes the LINBRK bit to the DATA register, causing the transmitter to
 * send a LIN break character. Used by Master nodes to initiate a frame header.
 *
 * @param[in] base  UART peripheral base pointer.
 */

static inline void UART_QueueBreakField(UART_Type * base)
{
    base->DATA = UART_DATA_LINBRK_MASK;
}

/* @} */

/*******************************************************************************
 * API
 ******************************************************************************/
#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * @name Initialization & De-initialization
 * @{
 */

/*!
 * @brief Initialize UART hardware for LIN network operation.
 *
 * Configures the UART instance for LIN communication: sets baud rate, 8N1
 * frame format, 13-bit break field length, enables break detect / Rx complete /
 * frame error interrupts, and enables transmitter and receiver.
 *
 * @param[in]  instance        UART instance number.
 * @param[in]  linUserConfig   Pointer to user configuration structure.
 * @param[out] linCurrentState Pointer to driver state structure (caller-allocated).
 * @return STATUS_SUCCESS on success, STATUS_ERROR if semaphore creation fails.
 *
 * @pre The UART peripheral clock must be enabled via clock_manager.
 * @post The LIN node enters IDLE state and is ready for communication.
 */
status_t LIN_UART_DRV_Init(uint32_t instance,
                             lin_user_config_t * linUserConfig,
                             lin_state_t * linCurrentState);

/*!
 * @brief Shut down the LIN UART interface.
 *
 * Disables transmitter, receiver, and all LIN-related interrupts. Destroys
 * TX/RX semaphores and sets the node state to UNINIT.
 *
 * @param[in] instance  UART instance number.
 */
void LIN_UART_DRV_Deinit(uint32_t instance);

/*!
 * @brief Fill a configuration structure with default values.
 *
 * Defaults: baudRate = 19200, autobaudEnable = false, timerCallback = NULL.
 *
 * @param[in]  isMaster       true = MASTER node, false = SLAVE node.
 * @param[out] linUserConfig  Pointer to configuration structure to fill.
 *
 * @note The timerGetTimeIntervalCallback must be assigned by the application
 *       after calling this function.
 */
void LIN_UART_DRV_GetDefaultConfig(bool isMaster,
                                     lin_user_config_t * linUserConfig);

/* @} */

/*!
 * @name Callback Management
 * @{
 */

/*!
 * @brief Install or replace the LIN event callback function.
 *
 * The callback is invoked from the IRQ handler on LIN events (PID received,
 * frame error, Tx/Rx complete, wakeup, etc.). Pass NULL to uninstall.
 *
 * @param[in] instance  UART instance number.
 * @param[in] function  New callback function pointer, or NULL.
 * @return Previous callback function pointer.
 *
 * @warning After installing a callback, it bypasses part of the default
 *          IRQ handler logic. The callback must manage txBuff/txSize indexes.
 */
lin_callback_t LIN_UART_DRV_InstallCallback(uint32_t instance,
                                              lin_callback_t function);

/* @} */

/*!
 * @name Frame Data Transmission
 * @{
 */

/*!
 * @brief Send frame data with automatic checksum (blocking).
 *
 * Calculates the checksum byte, appends it, and transmits the complete
 * frame response. Blocks until transmission completes or timeout occurs.
 *
 * @param[in] instance    UART instance number.
 * @param[in] txBuff      Source buffer (1-8 bytes).
 * @param[in] txSize      Number of data bytes to send (1-8).
 * @param[in] timeoutMSec Timeout in milliseconds.
 * @return STATUS_SUCCESS, STATUS_TIMEOUT, STATUS_BUSY, or STATUS_ERROR.
 *
 * @pre A frame header must have been received/sent so that currentPid is valid.
 */
status_t LIN_UART_DRV_SendFrameDataBlocking(uint32_t instance,
                                              const uint8_t * txBuff,
                                              uint8_t txSize,
                                              uint32_t timeoutMSec);

/*!
 * @brief Send frame data with automatic checksum (non-blocking).
 *
 * Initiates an asynchronous transmission. Use LIN_UART_DRV_GetTransmitStatus()
 * to poll for completion.
 *
 * @param[in] instance  UART instance number.
 * @param[in] txBuff    Source buffer (1-8 bytes).
 * @param[in] txSize    Number of data bytes to send (1-8).
 * @return STATUS_SUCCESS, STATUS_BUSY, or STATUS_ERROR.
 *
 * @note Set the timeout counter via LIN_UART_DRV_SetTimeoutCounter() before
 *       calling this function when using LIN_UART_DRV_TimeoutService().
 */
status_t LIN_UART_DRV_SendFrameData(uint32_t instance,
                                      const uint8_t * txBuff,
                                      uint8_t txSize);

/*!
 * @brief Query the status of a non-blocking transmission.
 *
 * @param[in]  instance       UART instance number.
 * @param[out] bytesRemaining Number of bytes still pending transmission.
 * @return STATUS_SUCCESS if complete, STATUS_BUSY if in progress,
 *         STATUS_TIMEOUT if timed out.
 */
status_t LIN_UART_DRV_GetTransmitStatus(uint32_t instance,
                                          uint8_t * bytesRemaining);

/* @} */

/*!
 * @name Frame Data Reception
 * @{
 */

/*!
 * @brief Receive frame data with checksum verification (blocking).
 *
 * Blocks until the specified number of bytes plus checksum are received,
 * or timeout occurs. The interrupt handler verifies the checksum automatically.
 *
 * @param[in]  instance    UART instance number.
 * @param[out] rxBuff      Destination buffer (1-8 bytes).
 * @param[in]  rxSize      Number of data bytes to receive (1-8).
 * @param[in]  timeoutMSec Timeout in milliseconds.
 * @return STATUS_SUCCESS, STATUS_TIMEOUT, STATUS_BUSY, or STATUS_ERROR.
 */
status_t LIN_UART_DRV_RecvFrmDataBlocking(uint32_t instance,
                                            uint8_t * rxBuff,
                                            uint8_t rxSize,
                                            uint32_t timeoutMSec);

/*!
 * @brief Receive frame data with checksum verification (non-blocking).
 *
 * Initiates asynchronous reception. Use LIN_UART_DRV_GetReceiveStatus()
 * to poll for completion.
 *
 * @param[in]  instance  UART instance number.
 * @param[out] rxBuff    Destination buffer (1-8 bytes).
 * @param[in]  rxSize    Number of data bytes to receive (1-8).
 * @return STATUS_SUCCESS, STATUS_BUSY, or STATUS_ERROR.
 *
 * @note Set the timeout counter via LIN_UART_DRV_SetTimeoutCounter() before
 *       calling this function when using LIN_UART_DRV_TimeoutService().
 */
status_t LIN_UART_DRV_RecvFrmData(uint32_t instance,
                                    uint8_t * rxBuff,
                                    uint8_t rxSize);

/*!
 * @brief Query the status of a non-blocking reception.
 *
 * @param[in]  instance       UART instance number.
 * @param[out] bytesRemaining Number of bytes still pending reception.
 * @return STATUS_SUCCESS if complete, STATUS_BUSY if in progress,
 *         STATUS_TIMEOUT if timed out.
 */
status_t LIN_UART_DRV_GetReceiveStatus(uint32_t instance,
                                         uint8_t * bytesRemaining);

/* @} */

/*!
 * @name Transfer Control
 * @{
 */

/*!
 * @brief Abort an ongoing non-blocking transmission or reception.
 *
 * Immediately terminates the current transfer and returns the node to IDLE.
 *
 * @param[in] instance  UART instance number.
 * @return STATUS_SUCCESS (always).
 */
status_t LIN_UART_DRV_AbortTransferData(uint32_t instance);

/* @} */

/*!
 * @name Frame Header (Master Only)
 * @{
 */

/*!
 * @brief Send a LIN frame header (non-blocking, Master only).
 *
 * Transmits Break field -> Sync byte (0x55) -> PID (with parity). The
 * function returns immediately after queuing the break field.
 *
 * @param[in] instance  UART instance number.
 * @param[in] id        Frame identifier (0x00-0x3F).
 * @return STATUS_SUCCESS, STATUS_BUSY, or STATUS_ERROR.
 *
 * @pre The node must be configured as MASTER and in IDLE or non-SLEEP state.
 */
status_t LIN_UART_DRV_MasterSendHeader(uint32_t instance,
                                         uint8_t id);

/* @} */

/*!
 * @name Node State & Power Management
 * @{
 */

/*!
 * @brief Transition the LIN node to sleep mode.
 *
 * Disables Rx complete and break detect interrupts. Enables Rx active edge
 * interrupt for wakeup detection.
 *
 * @param[in] instance  UART instance number.
 * @return STATUS_SUCCESS (always).
 */
status_t LIN_UART_DRV_GoToSleepMode(uint32_t instance);

/*!
 * @brief Transition the LIN node to idle state.
 *
 * Re-enables Rx complete, frame error, and break detect interrupts.
 * Clears bus busy flag.
 *
 * @param[in] instance  UART instance number.
 * @return STATUS_SUCCESS (always).
 */
status_t LIN_UART_DRV_GotoIdleState(uint32_t instance);

/*!
 * @brief Send a wakeup signal on the LIN bus.
 *
 * Transmits a dominant signal (wakeup byte) if the bus is not busy.
 * The wakeup signal duration satisfies LIN Specification (250 us - 5 ms).
 *
 * @param[in] instance  UART instance number.
 * @return STATUS_SUCCESS if sent, STATUS_BUSY if bus is occupied.
 */
status_t LIN_UART_DRV_SendWakeupSignal(uint32_t instance);

/*!
 * @brief Get the current LIN node state.
 *
 * @param[in] instance  UART instance number.
 * @return Current node state (see lin_node_state_t).
 */
lin_node_state_t LIN_UART_DRV_GetCurrentNodeState(uint32_t instance);

/* @} */

/*!
 * @name Timeout Management
 * @{
 */

/*!
 * @brief Timer tick handler for non-blocking transfer timeout detection.
 *
 * Call this function periodically from a timer ISR (recommended period:
 * 500 us). It decrements the timeout counter and triggers the callback
 * when timeout expires during data transmission or reception.
 *
 * @param[in] instance  UART instance number.
 */
void LIN_UART_DRV_TimeoutService(uint32_t instance);

/*!
 * @brief Set the timeout counter value.
 *
 * The actual timeout duration = timeoutValue * timer ISR period.
 * For example, with a 500 us timer: timeout = timeoutValue * 500 us.
 *
 * @param[in] instance      UART instance number.
 * @param[in] timeoutValue  Counter value to set.
 */
void LIN_UART_DRV_SetTimeoutCounter(uint32_t instance,
                                      uint32_t timeoutValue);

/* @} */

/*!
 * @name Interrupt Management
 * @{
 */

/*!
 * @brief Enable LIN UART hardware interrupts.
 *
 * Enables the appropriate interrupts based on current node state:
 * - SLEEP mode: Rx active edge interrupt only (for wakeup detection).
 * - Other states: Rx complete, frame error, and break detect interrupts.
 *
 * @param[in] instance  UART instance number.
 * @return STATUS_SUCCESS (always).
 */
status_t LIN_UART_DRV_EnableIRQ(uint32_t instance);

/*!
 * @brief Disable LIN UART hardware interrupts.
 *
 * @param[in] instance  UART instance number.
 * @return STATUS_SUCCESS (always).
 */
status_t LIN_UART_DRV_DisableIRQ(uint32_t instance);

/*!
 * @brief LIN UART combined interrupt handler.
 *
 * Handles break detect, Rx active edge, frame error, Rx data ready,
 * and Rx overrun events. Routes to appropriate internal processing
 * functions based on the interrupt source and current node state.
 *
 * @param[in] instance  UART instance number.
 *
 * @note This function is called from the ISR dispatch table in lin_irq.c.
 *       It is not intended to be called directly by application code.
 */
void LIN_UART_DRV_IRQHandler(uint32_t instance);

/* @} */

/*!
 * @name Autobaud
 * @{
 */

/*!
 * @brief Capture sync byte timing for automatic baud rate detection.
 *
 * Measures falling-edge intervals of the sync byte to determine the Master's
 * baud rate. Supported baud rates: 2400, 4800, 9600, 14400, 19200 bps.
 *
 * @param[in] instance  UART instance number.
 * @return STATUS_SUCCESS when baud rate is successfully detected,
 *         STATUS_BUSY while detection is in progress,
 *         STATUS_ERROR on break/wakeup signal error or baud rate mismatch.
 *
 * @pre Only valid for SLAVE nodes with autobaudEnable = true.
 * @pre Call from a timer input-capture ISR (both edges) with the capture
 *      pin externally connected to the UART RXD pin.
 */
status_t LIN_UART_DRV_AutoBaudCapture(uint32_t instance);

/* @} */

#if defined(__cplusplus)
}
#endif

#endif /* LIN_UART_DRIVER_H */
/*******************************************************************************
 * EOF
 ******************************************************************************/
