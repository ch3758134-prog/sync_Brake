/*
 * Copyright 2020-2022 Yuntu Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*!
 * @file lin_driver.h
 *
 * @brief LIN Driver - Public API for Local Interconnect Network communication.
 *
 * This header defines the application-level interface for the LIN peripheral
 * driver. It wraps the low-level UART-based LIN implementation
 * (LIN_UART_DRV_*) and provides a hardware-independent API for configuring
 * LIN nodes, transmitting/receiving frame data, managing node power states,
 * and handling protocol-level operations such as header generation, parity
 * computation, and checksum calculation.
 *
 * The APIs are organized into the following categories:
 *   - **Initialization & De-initialization** - Set up or tear down a LIN instance.
 *   - **Callback Management** - Install application-level event callbacks.
 *   - **Frame Data Transmission** - Blocking and non-blocking frame data send.
 *   - **Frame Data Reception** - Blocking and non-blocking frame data receive.
 *   - **Transfer Control** - Abort ongoing asynchronous transfers.
 *   - **Frame Header (Master)** - Initiate LIN frame headers (Master node only).
 *   - **Node State & Power Management** - Sleep, idle, and wakeup control.
 *   - **Timeout Management** - Timer-based timeout for non-blocking transfers.
 *   - **Interrupt Management** - Enable, disable, and dispatch LIN interrupts.
 *   - **Protocol Utilities** - Parity and checksum computation helpers.
 *   - **Autobaud** - Automatic baud rate detection for Slave nodes.
 *
 * @note The UART peripheral clock must be enabled (via clock_manager) before
 *       calling any function in this module.
 */

#ifndef LIN_DRIVER_H
#define LIN_DRIVER_H

/*******************************************************************************
 * Includes
 ******************************************************************************/
#include <stdbool.h>
#include <stddef.h>
#include "status.h"
#include "interrupt_manager.h"
#include "osif.h"

/*!
 * @addtogroup lin
 * @brief Local Interconnect Network Peripheral Driver - Public API.
 * @details Provides instance-based APIs for LIN 2.x Master/Slave communication
 *          over UART hardware. Supports blocking and non-blocking frame data
 *          transfer, automatic checksum (classic/enhanced) computation, autobaud
 *          detection, sleep/wakeup management, and configurable event callbacks.
 * @{
 */

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/*! @brief Node function selector: Slave node. */
#define SLAVE  0U
/*! @brief Node function selector: Master node. */
#define MASTER 1U
/*! @brief Parity action selector: generate parity bits from a raw frame ID. */
#define MAKE_PARITY 0U
/*! @brief Parity action selector: verify parity bits of a received PID. */
#define CHECK_PARITY 1U

/* Table to save ISR pointers for UART instances */
extern isr_t g_linUartIsrs[UART_INSTANCE_COUNT];

#ifdef UART_ERR_IRQS
/* Table to save ERR ISR pointers for UART instances */
extern isr_t g_linUartErrIsrs[UART_INSTANCE_COUNT];
#endif

/*******************************************************************************
 * Type Definitions
 ******************************************************************************/

/*!
 * @brief Timer callback function type for signal timing measurement.
 *
 * The LIN driver calls this function during autobaud detection and wakeup
 * signal measurement to obtain the elapsed time between two consecutive
 * signal edges on the LIN bus.
 *
 * The application must implement this callback using a hardware timer
 * configured in input-capture mode with the capture pin connected to the
 * UART RXD line.
 *
 * @param[out] nanoSeconds  Pointer to receive the measured time interval
 *                          in nanoseconds.
 * @return Timer counter value at the moment of capture (implementation-defined).
 */
typedef uint32_t (*lin_timer_get_time_interval_t)(uint32_t *nanoSeconds);

/*!
 * @brief LIN user configuration structure.
 *
 * Holds all parameters needed to initialize a LIN node instance. Pass this
 * structure to LIN_DRV_Init() to configure the hardware, or use
 * LIN_DRV_GetDefaultConfig() to populate it with default values.
 *
 * | Field                          | Type                              | Description                                                    |
 * |--------------------------------|-----------------------------------|----------------------------------------------------------------|
 * | baudRate                       | uint32_t                          | Communication baud rate in bps (e.g. 9600, 19200).             |
 * | nodeFunction                   | bool                              | Node role: true = MASTER, false = SLAVE.                       |
 * | autobaudEnable                 | bool                              | Enable automatic baud rate detection (Slave only).             |
 * | timerGetTimeIntervalCallback   | lin_timer_get_time_interval_t     | Application callback for edge-timing measurement.             |
 * | classicPID                     | uint8_t *                         | Array of PIDs that require classic checksum.                   |
 * | numOfClassicPID                | uint8_t                           | Number of entries in the classicPID array.                     |
 */
typedef struct
{
    uint32_t baudRate;                        /*!< Communication baud rate in bps (e.g. 19200, 9600). */
    bool nodeFunction;                        /*!< Node function: true = MASTER, false = SLAVE. */
    bool autobaudEnable;                      /*!< Enable automatic baud rate detection (Slave only). */
    lin_timer_get_time_interval_t timerGetTimeIntervalCallback;    /*!< Timer callback to measure time intervals in nanoseconds. */
    uint8_t *classicPID;                      /*!< Array of PIDs that use classic checksum. */
    uint8_t numOfClassicPID;                  /*!< Number of entries in classicPID array. */
} lin_user_config_t;

/*!
 * @brief LIN bus event identifiers.
 *
 * Reported to the application via the installed callback function during
 * LIN communication. Each value represents a distinct protocol-level or
 * hardware-level event on the LIN bus.
 *
 * | Value                    | Meaning                                             |
 * |--------------------------|-----------------------------------------------------|
 * | LIN_NO_EVENT             | No event has occurred.                               |
 * | LIN_WAKEUP_SIGNAL        | A wakeup signal was detected on the bus.             |
 * | LIN_BAUDRATE_ADJUSTED    | Slave baud rate synchronized to Master (autobaud).   |
 * | LIN_RECV_BREAK_FIELD_OK  | Break field received and validated.                  |
 * | LIN_SYNC_OK              | Sync byte (0x55) received correctly.                 |
 * | LIN_SYNC_ERROR           | Sync byte mismatch - expected 0x55.                  |
 * | LIN_PID_OK               | Protected identifier received/sent with valid parity.|
 * | LIN_PID_ERROR            | PID parity check failed.                             |
 * | LIN_FRAME_ERROR          | UART framing error (stop-bit violation).             |
 * | LIN_READBACK_ERROR       | Transmitted byte read-back does not match sent data. |
 * | LIN_CHECKSUM_ERROR       | Frame checksum verification failed.                  |
 * | LIN_TX_COMPLETED         | Frame data transmission completed successfully.      |
 * | LIN_RX_COMPLETED         | Frame data reception completed successfully.         |
 * | LIN_RX_OVERRUN           | UART receiver overrun - data lost.                   |
 */
typedef enum
{
    LIN_NO_EVENT = 0x00U,              /*!< No event yet. */
    LIN_WAKEUP_SIGNAL = 0x01U,         /*!< Wakeup signal detected on the bus. */
    LIN_BAUDRATE_ADJUSTED = 0x02U,     /*!< Slave baud rate synchronized to Master (autobaud). */
    LIN_RECV_BREAK_FIELD_OK = 0x03U,   /*!< Break field received and validated. */
    LIN_SYNC_OK = 0x04U,               /*!< Sync byte (0x55) received correctly. */
    LIN_SYNC_ERROR = 0x05U,            /*!< Sync byte mismatch. */
    LIN_PID_OK = 0x06U,                /*!< PID transmitted or received with valid parity. */
    LIN_PID_ERROR = 0x07U,             /*!< PID parity verification failed. */
    LIN_FRAME_ERROR = 0x08U,           /*!< UART framing error (stop-bit violation). */
    LIN_READBACK_ERROR = 0x09U,        /*!< Transmitted data read-back mismatch. */
    LIN_CHECKSUM_ERROR = 0x0AU,        /*!< Frame checksum verification failed. */
    LIN_TX_COMPLETED = 0x0BU,          /*!< Frame data transmission completed. */
    LIN_RX_COMPLETED = 0x0CU,          /*!< Frame data reception completed. */
    LIN_RX_OVERRUN = 0x0DU             /*!< UART Rx overrun - data lost. */
} lin_event_id_t;

/*!
 * @brief LIN node state machine states.
 *
 * Represents the current operational phase of the LIN node. The state machine
 * progresses through these states during frame header and data transfer.
 *
 * | Value                             | Description                                    |
 * |-----------------------------------|------------------------------------------------|
 * | LIN_NODE_STATE_UNINIT             | Driver not yet initialized.                    |
 * | LIN_NODE_STATE_SLEEP_MODE         | Low-power mode; wakeup detection active.       |
 * | LIN_NODE_STATE_IDLE               | Ready for next frame transaction.              |
 * | LIN_NODE_STATE_SEND_BREAK_FIELD   | Master is transmitting the break field.        |
 * | LIN_NODE_STATE_RECV_SYNC          | Waiting for / receiving the sync byte.         |
 * | LIN_NODE_STATE_SEND_PID           | Master is transmitting the PID byte.           |
 * | LIN_NODE_STATE_RECV_PID           | Receiving the PID byte.                        |
 * | LIN_NODE_STATE_RECV_DATA          | Receiving frame response data bytes.           |
 * | LIN_NODE_STATE_RECV_DATA_COMPLETED| Frame response reception finished.             |
 * | LIN_NODE_STATE_SEND_DATA          | Transmitting frame response data bytes.        |
 * | LIN_NODE_STATE_SEND_DATA_COMPLETED| Frame response transmission finished.          |
 */
typedef enum
{
    LIN_NODE_STATE_UNINIT = 0x00U,              /*!< Driver not yet initialized. */
    LIN_NODE_STATE_SLEEP_MODE = 0x01U,          /*!< Low-power sleep; wakeup detection active. */
    LIN_NODE_STATE_IDLE = 0x02U,                /*!< Idle - ready for next frame transaction. */
    LIN_NODE_STATE_SEND_BREAK_FIELD = 0x03U,    /*!< Master transmitting break field. */
    LIN_NODE_STATE_RECV_SYNC = 0x04U,           /*!< Receiving sync byte (0x55). */
    LIN_NODE_STATE_SEND_PID = 0x05U,            /*!< Master transmitting PID byte. */
    LIN_NODE_STATE_RECV_PID = 0x06U,            /*!< Receiving PID byte. */
    LIN_NODE_STATE_RECV_DATA = 0x07U,           /*!< Receiving frame response data. */
    LIN_NODE_STATE_RECV_DATA_COMPLETED = 0x08U, /*!< Frame response reception finished. */
    LIN_NODE_STATE_SEND_DATA = 0x09U,           /*!< Transmitting frame response data. */
    LIN_NODE_STATE_SEND_DATA_COMPLETED = 0x0AU  /*!< Frame response transmission finished. */
} lin_node_state_t;

/*!
 * @brief LIN driver event callback function type.
 *
 * Invoked from the interrupt handler when a LIN protocol event occurs. The
 * application can inspect @c linState->currentEventId to determine the event
 * type and take appropriate action (e.g. prepare response data after PID
 * reception).
 *
 * @param[in] instance  LIN hardware instance number (0-based).
 * @param[in] linState  Pointer to the driver runtime state (lin_state_t).
 */
typedef void (*lin_callback_t)(uint32_t instance, void *linState);

/*!
 * @brief LIN driver runtime state structure.
 *
 * Maintains all runtime data for a single LIN instance: data buffers, byte
 * counters, transfer flags, state machine state, and blocking-mode
 * synchronization primitives.
 *
 * The application allocates memory for this structure and passes it to
 * LIN_DRV_Init(). The driver does not perform any dynamic memory allocation.
 *
 * | Field                     | Type            | Description                                             |
 * |---------------------------|-----------------|---------------------------------------------------------|
 * | txBuff                    | const uint8_t * | Pointer to the active transmit data buffer.             |
 * | rxBuff                    | uint8_t *       | Pointer to the active receive data buffer.              |
 * | cntByte                   | uint8_t         | Bytes already transferred in the current transaction.   |
 * | txSize                    | uint8_t         | Total bytes to transmit (data + checksum).              |
 * | rxSize                    | uint8_t         | Total bytes to receive (data + checksum).               |
 * | checkSum                  | uint8_t         | Computed or received checksum value.                    |
 * | isTxBusy                  | bool            | Transmit operation in progress.                         |
 * | isRxBusy                  | bool            | Receive operation in progress.                          |
 * | isBusBusy                 | bool            | Bus occupied by header or data transfer.                |
 * | isTxBlocking              | bool            | Current TX uses blocking (semaphore) mode.              |
 * | isRxBlocking              | bool            | Current RX uses blocking (semaphore) mode.              |
 * | Callback                  | lin_callback_t  | User-installed event callback (may be NULL).            |
 * | currentId                 | uint8_t         | Current frame ID (0x00-0x3F, without parity).           |
 * | currentPid                | uint8_t         | Current protected ID (frame ID with parity bits).       |
 * | currentEventId            | lin_event_id_t  | Most recent LIN bus event identifier.                   |
 * | currentNodeState          | lin_node_state_t| Current state machine state.                            |
 * | timeoutCounter            | uint32_t        | Timeout tick counter (decremented by TimeoutService).   |
 * | timeoutCounterFlag        | bool            | Set when timeout counter reaches zero.                  |
 * | baudrateEvalEnable        | bool            | Autobaud evaluation in progress.                        |
 * | fallingEdgeInterruptCount | uint8_t         | Falling-edge count during sync byte (autobaud).         |
 * | linSourceClockFreq        | uint32_t        | UART source clock frequency in Hz.                      |
 * | txCompleted               | semaphore_t     | Semaphore signaled on blocking TX completion.           |
 * | rxCompleted               | semaphore_t     | Semaphore signaled on blocking RX completion.           |
 */
typedef struct
{
    const uint8_t *txBuff;                     /*!< Pointer to transmit data buffer. */
    uint8_t *rxBuff;                           /*!< Pointer to receive data buffer. */
    uint8_t cntByte;                           /*!< Number of bytes already transmitted or received. */
    volatile uint8_t txSize;                   /*!< Total number of bytes to transmit (data + checksum). */
    volatile uint8_t rxSize;                   /*!< Total number of bytes to receive (data + checksum). */
    uint8_t checkSum;                          /*!< Checksum byte value. */
    volatile bool isTxBusy;                    /*!< True if transmitting frame data. */
    volatile bool isRxBusy;                    /*!< True if receiving frame data. */
    volatile bool isBusBusy;                   /*!< True if bus is occupied (header or data transfer). */
    volatile bool isTxBlocking;                /*!< True if transmit uses blocking mode. */
    volatile bool isRxBlocking;                /*!< True if receive uses blocking mode. */
    lin_callback_t Callback;                   /*!< User-installed event callback function. */
    uint8_t currentId;                         /*!< Current frame identifier (0x00-0x3F). */
    uint8_t currentPid;                        /*!< Current protected identifier (ID with parity). */
    volatile lin_event_id_t currentEventId;    /*!< Most recent LIN event. */
    volatile lin_node_state_t currentNodeState;/*!< Current node state machine state. */
    volatile uint32_t timeoutCounter;          /*!< Timeout counter (decremented by TimeoutService). */
    volatile bool timeoutCounterFlag;          /*!< Set true when timeout counter reaches zero. */
    volatile bool baudrateEvalEnable;          /*!< True while autobaud evaluation is in progress. */
    volatile uint8_t fallingEdgeInterruptCount;/*!< Falling edge count during sync byte (autobaud). */
    uint32_t linSourceClockFreq;               /*!< UART source clock frequency in Hz. */
    semaphore_t txCompleted;                   /*!< Semaphore for blocking transmit completion. */
    semaphore_t rxCompleted;                   /*!< Semaphore for blocking receive completion. */
} lin_state_t;

/*******************************************************************************
 * API
 ******************************************************************************/

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 * Initialization & De-initialization
 ******************************************************************************/
/*!
 * @name Initialization & De-initialization
 * @brief Functions for setting up and tearing down a LIN driver instance.
 * @{
 */

/*!
 * @brief Initialize the LIN driver with application-provided configuration.
 *
 * Configures the underlying UART hardware for LIN communication: applies the
 * requested baud rate, 8N1 frame format, break field detection, and installs
 * the interrupt handler. The node enters IDLE state upon successful return.
 *
 * @param[in]  instance        LIN hardware instance index (0-based). Must be
 *                             less than UART_INSTANCE_COUNT.
 * @param[in]  linUserConfig   Pointer to the user configuration structure.
 *                             Must not be NULL.
 * @param[out] linCurrentState Pointer to a caller-allocated runtime state
 *                             structure. The driver writes initial state here.
 * @return Execution status.
 * @retval STATUS_SUCCESS  Initialization completed; node is in IDLE state.
 * @retval STATUS_ERROR    Semaphore creation failed.
 *
 * @pre  The UART peripheral clock must be enabled via clock_manager.
 * @post The LIN node is in IDLE state and ready for communication.
 *
 * @note Use LIN_DRV_GetDefaultConfig() to populate the configuration
 *       structure with sensible defaults before calling this function.
 */
status_t LIN_DRV_Init(uint32_t instance,
                      lin_user_config_t *linUserConfig,
                      lin_state_t *linCurrentState);

/*!
 * @brief De-initialize the LIN driver, releasing all resources.
 *
 * Disables the UART transmitter, receiver, and all LIN-related interrupts.
 * Destroys internal semaphores and transitions the node to UNINIT state.
 * The instance may be re-initialized with LIN_DRV_Init() afterwards.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 *
 * @note This function does NOT disable the UART peripheral clock. The
 *       application is responsible for clock management.
 */
void LIN_DRV_Deinit(uint32_t instance);

/*!
 * @brief Populate a configuration structure with default LIN parameters.
 *
 * Fills @a linUserConfig with default values suitable for most applications:
 *   - baudRate:       19200 bps
 *   - autobaudEnable: false
 *   - classicPID:     NULL (all frames use enhanced checksum)
 *   - numOfClassicPID: 0
 *   - timerGetTimeIntervalCallback: NULL
 *
 * @param[in]  isMaster       true = configure as MASTER node,
 *                            false = configure as SLAVE node.
 * @param[out] linUserConfig  Pointer to the configuration structure to fill.
 *                            Must not be NULL.
 *
 * @warning The timerGetTimeIntervalCallback field is set to NULL by this
 *          function. If autobaud or wakeup detection is needed, the
 *          application must assign a valid timer callback before calling
 *          LIN_DRV_Init().
 */
void LIN_DRV_GetDefaultConfig(bool isMaster,
                              lin_user_config_t *linUserConfig);

/*! @} */ /* End of Initialization & De-initialization */

/*******************************************************************************
 * Callback Management
 ******************************************************************************/
/*!
 * @name Callback Management
 * @brief Install or replace the application event callback.
 * @{
 */

/*!
 * @brief Install or replace the LIN event callback function.
 *
 * The callback is invoked from the interrupt handler whenever a LIN bus event
 * occurs (e.g. PID received, frame complete, checksum error, wakeup). Pass
 * NULL to uninstall the current callback and restore default IRQ handling.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @param[in] function  New callback function pointer, or NULL to uninstall.
 * @return Previous callback function pointer (NULL if none was installed).
 *
 * @warning After a callback is installed it bypasses part of the default
 *          IRQ handler logic. The callback is responsible for managing
 *          txBuff/txSize indexing during data transmission.
 */
lin_callback_t LIN_DRV_InstallCallback(uint32_t instance,
                                       lin_callback_t function);

/*! @} */ /* End of Callback Management */

/*******************************************************************************
 * Frame Data Transmission
 ******************************************************************************/
/*!
 * @name Frame Data Transmission
 * @brief Blocking and non-blocking functions for sending LIN frame response data.
 * @{
 */

/*!
 * @brief Send frame response data with automatic checksum (blocking).
 *
 * Computes the appropriate checksum byte (classic or enhanced, based on the
 * current PID), appends it to the data, and transmits the complete frame
 * response. The function blocks until all bytes have been sent or the
 * specified timeout expires.
 *
 * @param[in] instance    LIN hardware instance index (0-based).
 * @param[in] txBuff      Pointer to the source data buffer. Must not be NULL.
 * @param[in] txSize      Number of data bytes to send (1-8).
 * @param[in] timeoutMSec Maximum time to wait for completion, in milliseconds.
 * @return Execution status.
 * @retval STATUS_SUCCESS  All data bytes and checksum transmitted successfully.
 * @retval STATUS_TIMEOUT  Transmission did not complete within the timeout.
 * @retval STATUS_BUSY     Bus is currently occupied by another transfer.
 * @retval STATUS_ERROR    Invalid txSize (0 or >8), or node is in SLEEP mode.
 *
 * @pre A frame header must have been received or sent so that currentPid is
 *      valid for checksum computation.
 */
status_t LIN_DRV_SendFrameDataBlocking(uint32_t instance,
                                       const uint8_t *txBuff,
                                       uint8_t txSize,
                                       uint32_t timeoutMSec);

/*!
 * @brief Send frame response data with automatic checksum (non-blocking).
 *
 * Initiates an asynchronous frame response transmission. The function returns
 * immediately after starting the transfer. Use LIN_DRV_GetTransmitStatus()
 * to poll for completion and remaining byte count.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @param[in] txBuff    Pointer to the source data buffer. Must not be NULL.
 * @param[in] txSize    Number of data bytes to send (1-8).
 * @return Execution status.
 * @retval STATUS_SUCCESS  Transfer initiated successfully.
 * @retval STATUS_BUSY     Bus is currently occupied by another transfer.
 * @retval STATUS_ERROR    Invalid txSize (0 or >8), or node is in SLEEP mode.
 *
 * @note When using LIN_DRV_TimeoutService() for timeout detection, set the
 *       timeout counter via LIN_DRV_SetTimeoutCounter() before calling this
 *       function. Actual timeout = timeoutValue * timer ISR period.
 */
status_t LIN_DRV_SendFrameData(uint32_t instance,
                               const uint8_t *txBuff,
                               uint8_t txSize);

/*!
 * @brief Query the status of a non-blocking frame data transmission.
 *
 * Returns whether the most recent non-blocking send operation has completed,
 * is still in progress, or has timed out. Optionally reports the number of
 * bytes remaining to be transmitted.
 *
 * @param[in]  instance       LIN hardware instance index (0-based).
 * @param[out] bytesRemaining Pointer to receive the number of bytes still
 *                            pending. May be NULL if not needed.
 * @return Execution status.
 * @retval STATUS_SUCCESS  Transmission completed successfully.
 * @retval STATUS_BUSY     Transmission is still in progress.
 * @retval STATUS_TIMEOUT  Transmission timed out before completion.
 */
status_t LIN_DRV_GetTransmitStatus(uint32_t instance,
                                   uint8_t *bytesRemaining);

/*! @} */ /* End of Frame Data Transmission */

/*******************************************************************************
 * Frame Data Reception
 ******************************************************************************/
/*!
 * @name Frame Data Reception
 * @brief Blocking and non-blocking functions for receiving LIN frame response data.
 * @{
 */

/*!
 * @brief Receive frame response data with checksum verification (blocking).
 *
 * Blocks until the specified number of data bytes plus checksum byte are
 * received, or the timeout expires. The interrupt handler automatically
 * verifies the checksum against the expected value computed from currentPid.
 *
 * @param[in]  instance    LIN hardware instance index (0-based).
 * @param[out] rxBuff      Pointer to the destination buffer. Must not be NULL.
 * @param[in]  rxSize      Number of data bytes to receive (1-8).
 * @param[in]  timeoutMSec Maximum time to wait for completion, in milliseconds.
 * @return Execution status.
 * @retval STATUS_SUCCESS  All data received and checksum verified.
 * @retval STATUS_TIMEOUT  Reception did not complete or checksum was incorrect.
 * @retval STATUS_BUSY     Bus is currently occupied by another transfer.
 * @retval STATUS_ERROR    Invalid rxSize (0 or >8), or node is in SLEEP mode.
 *
 * @warning On STATUS_TIMEOUT return, the contents of @a rxBuff may be
 *          partially filled and should not be trusted.
 */
status_t LIN_DRV_ReceiveFrameDataBlocking(uint32_t instance,
                                          uint8_t *rxBuff,
                                          uint8_t rxSize,
                                          uint32_t timeoutMSec);

/*!
 * @brief Receive frame response data with checksum verification (non-blocking).
 *
 * Initiates an asynchronous frame response reception. The function returns
 * immediately. Use LIN_DRV_GetReceiveStatus() to poll for completion. The
 * interrupt handler verifies the checksum automatically upon reception of
 * the last byte.
 *
 * @param[in]  instance  LIN hardware instance index (0-based).
 * @param[out] rxBuff    Pointer to the destination buffer. Must not be NULL.
 * @param[in]  rxSize    Number of data bytes to receive (1-8).
 * @return Execution status.
 * @retval STATUS_SUCCESS  Reception initiated successfully.
 * @retval STATUS_BUSY     Bus is currently occupied by another transfer.
 * @retval STATUS_ERROR    Invalid rxSize (0 or >8), or node is in SLEEP mode.
 *
 * @note When using LIN_DRV_TimeoutService() for timeout detection, set the
 *       timeout counter via LIN_DRV_SetTimeoutCounter() before calling this
 *       function. Actual timeout = timeoutValue * timer ISR period.
 */
status_t LIN_DRV_ReceiveFrameData(uint32_t instance,
                                  uint8_t *rxBuff,
                                  uint8_t rxSize);

/*!
 * @brief Query the status of a non-blocking frame data reception.
 *
 * Returns whether the most recent non-blocking receive operation has
 * completed, is still in progress, or has timed out. Optionally reports
 * the number of bytes still pending.
 *
 * @param[in]  instance       LIN hardware instance index (0-based).
 * @param[out] bytesRemaining Pointer to receive the number of bytes still
 *                            pending. May be NULL if not needed.
 * @return Execution status.
 * @retval STATUS_SUCCESS  Reception completed and checksum verified.
 * @retval STATUS_BUSY     Reception is still in progress.
 * @retval STATUS_TIMEOUT  Reception timed out or checksum error detected.
 */
status_t LIN_DRV_GetReceiveStatus(uint32_t instance,
                                  uint8_t *bytesRemaining);

/*! @} */ /* End of Frame Data Reception */

/*******************************************************************************
 * Transfer Control
 ******************************************************************************/
/*!
 * @name Transfer Control
 * @brief Functions for aborting ongoing asynchronous transfers.
 * @{
 */

/*!
 * @brief Abort an ongoing non-blocking transmission or reception.
 *
 * Immediately terminates the current asynchronous frame data transfer and
 * returns the node to IDLE state. Any partially transferred data is discarded.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @return Execution status.
 * @retval STATUS_SUCCESS  Transfer aborted (always succeeds).
 */
status_t LIN_DRV_AbortTransferData(uint32_t instance);

/*! @} */ /* End of Transfer Control */

/*******************************************************************************
 * Frame Header (Master Only)
 ******************************************************************************/
/*!
 * @name Frame Header (Master Only)
 * @brief Master-only function for initiating a LIN frame header on the bus.
 * @{
 */

/*!
 * @brief Send a LIN frame header on the bus (Master only, non-blocking).
 *
 * Transmits the complete LIN frame header sequence: Break field -> Sync byte
 * (0x55) -> PID (frame ID with parity bits). The function returns immediately
 * after queuing the break field; the remaining header bytes are transmitted
 * via the interrupt handler.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @param[in] id        Frame identifier (0x00-0x3F). The driver appends
 *                      parity bits P0 and P1 automatically.
 * @return Execution status.
 * @retval STATUS_SUCCESS  Header transmission initiated.
 * @retval STATUS_BUSY     Bus is currently occupied by another transfer.
 * @retval STATUS_ERROR    Node is not configured as MASTER, or @a id is out
 *                         of range (>0x3F), or node is in SLEEP mode.
 *
 * @pre The node must have been initialized as MASTER via LIN_DRV_Init().
 */
status_t LIN_DRV_MasterSendHeader(uint32_t instance,
                                  uint8_t id);

/*! @} */ /* End of Frame Header (Master Only) */

/*******************************************************************************
 * Node State & Power Management
 ******************************************************************************/
/*!
 * @name Node State & Power Management
 * @brief Functions for controlling LIN node power states and bus wakeup.
 * @{
 */

/*!
 * @brief Transition the LIN node into sleep mode.
 *
 * Sets the node state to LIN_NODE_STATE_SLEEP_MODE. In sleep mode the
 * driver disables normal data reception interrupts and enables the Rx
 * active-edge interrupt for wakeup signal detection.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @return Execution status.
 * @retval STATUS_SUCCESS  Node entered sleep mode (always succeeds).
 */
status_t LIN_DRV_GoToSleepMode(uint32_t instance);

/*!
 * @brief Transition the LIN node into idle state.
 *
 * Sets the node state to LIN_NODE_STATE_IDLE. Re-enables normal data
 * reception interrupts (Rx complete, frame error, break detect) and
 * clears the bus-busy flag. Typically called after wakeup or error recovery.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @return Execution status.
 * @retval STATUS_SUCCESS  Node entered idle state (always succeeds).
 */
status_t LIN_DRV_GotoIdleState(uint32_t instance);

/*!
 * @brief Send a wakeup signal on the LIN bus.
 *
 * Transmits a dominant-level wakeup signal to wake all sleeping nodes on
 * the bus. The wakeup signal duration conforms to LIN Specification
 * requirements (250 us - 5 ms dominant pulse).
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @return Execution status.
 * @retval STATUS_SUCCESS  Wakeup signal sent successfully.
 * @retval STATUS_BUSY     Bus is currently occupied; wakeup not sent.
 */
status_t LIN_DRV_SendWakeupSignal(uint32_t instance);

/*!
 * @brief Retrieve the current LIN node state.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @return Current node state (see lin_node_state_t).
 */
lin_node_state_t LIN_DRV_GetCurrentNodeState(uint32_t instance);

/*! @} */ /* End of Node State & Power Management */

/*******************************************************************************
 * Timeout Management
 ******************************************************************************/
/*!
 * @name Timeout Management
 * @brief Timer-based timeout detection for non-blocking transfers.
 * @{
 */

/*!
 * @brief Timer tick handler for non-blocking transfer timeout detection.
 *
 * Call this function periodically from a hardware timer ISR to enable
 * timeout detection during non-blocking frame data transmission and
 * reception. Each call decrements the internal timeout counter by one.
 * When the counter reaches zero during an active transfer, the driver
 * invokes the event callback with a timeout indication.
 *
 * Recommended timer ISR period: 500 us. Actual timeout duration equals
 * the counter value set via LIN_DRV_SetTimeoutCounter() multiplied by
 * the timer ISR period.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 *
 * @note This function is optional. If timeout detection is not needed,
 *       the application does not need to call it.
 */
void LIN_DRV_TimeoutService(uint32_t instance);

/*!
 * @brief Set the timeout counter for non-blocking transfer timeout detection.
 *
 * Loads the initial value of the internal timeout counter. This counter is
 * decremented each time LIN_DRV_TimeoutService() is invoked from a timer
 * ISR. Set this value before initiating a non-blocking transfer.
 *
 * Actual timeout = @a timeoutValue x timer ISR period. For example, with
 * a 500 us timer: timeout = timeoutValue x 500 us.
 *
 * @param[in] instance      LIN hardware instance index (0-based).
 * @param[in] timeoutValue  Counter initial value.
 */
void LIN_DRV_SetTimeoutCounter(uint32_t instance,
                               uint32_t timeoutValue);

/*! @} */ /* End of Timeout Management */

/*******************************************************************************
 * Interrupt Management
 ******************************************************************************/
/*!
 * @name Interrupt Management
 * @brief Functions for enabling, disabling, and dispatching LIN interrupts.
 * @{
 */

/*!
 * @brief Enable LIN hardware interrupts.
 *
 * Enables the appropriate UART interrupts for the current node state:
 * - **SLEEP mode**: Rx active-edge interrupt only (for wakeup detection).
 * - **Other states**: Rx data ready, frame error, and break detect interrupts.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @return Execution status.
 * @retval STATUS_SUCCESS  Interrupts enabled (always succeeds).
 */
status_t LIN_DRV_EnableIRQ(uint32_t instance);

/*!
 * @brief Disable LIN hardware interrupts.
 *
 * Disables all LIN-related UART interrupts for the specified instance.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @return Execution status.
 * @retval STATUS_SUCCESS  Interrupts disabled (always succeeds).
 */
status_t LIN_DRV_DisableIRQ(uint32_t instance);

/*!
 * @brief LIN interrupt request handler.
 *
 * Top-level ISR dispatcher for LIN events. Routes the interrupt to the
 * underlying UART LIN handler (LIN_UART_DRV_IRQHandler) which processes
 * break detection, Rx data, frame errors, and overrun conditions.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 *
 * @note This function is registered in the ISR dispatch table during
 *       LIN_DRV_Init(). It should not be called directly by the application.
 */
void LIN_DRV_IRQHandler(uint32_t instance);

/*! @} */ /* End of Interrupt Management */

/*******************************************************************************
 * Protocol Utilities
 ******************************************************************************/
/*!
 * @name Protocol Utilities
 * @brief LIN protocol helper functions for parity and checksum computation.
 * @{
 */

/*!
 * @brief Compute or verify the parity bits of a LIN identifier.
 *
 * Depending on @a typeAction this function either generates or checks the
 * two parity bits (P0, P1) of a LIN frame identifier:
 *
 * - **MAKE_PARITY (0)**: Accepts a 6-bit frame ID (0x00-0x3F) in @a PID
 *   and returns the complete 8-bit Protected Identifier with parity bits
 *   inserted at bits 6 and 7.
 *
 * - **CHECK_PARITY (1)**: Accepts an 8-bit PID and verifies the parity.
 *   Returns the 6-bit frame ID if parity is correct, or 0xFF if incorrect.
 *
 * @param[in] PID        Frame ID (when making parity) or full PID (when
 *                       checking parity).
 * @param[in] typeAction MAKE_PARITY (0) to generate, CHECK_PARITY (1) to
 *                       verify.
 * @return Result depends on @a typeAction:
 * @retval PID   (8-bit) When making parity - the Protected Identifier.
 * @retval ID    (6-bit) When checking parity - the extracted frame ID.
 * @retval 0xFF  When checking parity - parity bits are incorrect.
 */
uint8_t LIN_DRV_ProcessParity(uint8_t PID,
                              uint8_t typeAction);

/*!
 * @brief Compute the checksum byte for a LIN frame.
 *
 * Calculates either classic or enhanced checksum depending on the PID:
 * - **Classic checksum** (data bytes only): applied when PID corresponds to
 *   diagnostic frames (ID 0x3C, 0x3D, 0x3E, 0x3F) or when @a PID is
 *   explicitly set to 0.
 * - **Enhanced checksum** (PID + data bytes): applied for all other PIDs.
 *
 * @param[in] buffer     Pointer to the frame data buffer. Must not be NULL.
 * @param[in] sizeBuffer Number of data bytes in @a buffer (1-8).
 * @param[in] PID        Protected Identifier. Set to 0 to force classic
 *                       checksum regardless of frame ID.
 * @return Computed checksum byte (inverted modulo-256 sum).
 */
uint8_t LIN_DRV_MakeChecksumByte(const uint8_t *buffer,
                                 uint8_t sizeBuffer,
                                 uint8_t PID);

/*! @} */ /* End of Protocol Utilities */

/*******************************************************************************
 * Autobaud
 ******************************************************************************/
/*!
 * @name Autobaud
 * @brief Automatic baud rate detection for LIN Slave nodes.
 * @{
 */

/*!
 * @brief Capture sync byte timing for automatic baud rate detection.
 *
 * Measures falling-edge intervals during the sync byte (0x55) reception to
 * determine the Master node's baud rate. The detected baud rate is applied
 * to the UART hardware automatically. Supported baud rates: 2400, 4800,
 * 9600, 14400, and 19200 bps.
 *
 * This function must be called from a timer input-capture ISR configured
 * for both rising and falling edges, with the capture pin externally wired
 * to the UART RXD pin.
 *
 * @param[in] instance  LIN hardware instance index (0-based).
 * @return Execution status.
 * @retval STATUS_SUCCESS  Baud rate detected and applied successfully.
 * @retval STATUS_BUSY     Detection still in progress (more edges expected).
 * @retval STATUS_ERROR    Break/wakeup signal error or unsupported baud rate.
 *
 * @pre Only valid for SLAVE nodes with autobaudEnable set to true.
 * @pre The timerGetTimeIntervalCallback must be configured in lin_user_config_t.
 */
status_t LIN_DRV_AutoBaudCapture(uint32_t instance);

/*! @} */ /* End of Autobaud */

#if defined(__cplusplus)
}
#endif

/*! @} */ /* End of lin group */

#endif /* LIN_DRIVER_H */
/*******************************************************************************
 * EOF
 ******************************************************************************/
