#ifndef ARETE_UART_TRANSPORT_TYPES_H
#define ARETE_UART_TRANSPORT_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file uart_transport_types.h
 * @brief Hardware-independent UART transport public types.
 *
 * This header must not depend on STM32 HAL, BSP handles,
 * an RTOS, or dynamic memory allocation.
 *
 * Public transport operations and status snapshots are
 * intended for a single main execution context.
 */

/**
 * @brief Logical transport ports.
 *
 * The order follows the existing BSP logical port order.
 * The BSP adapter must perform explicit port mapping.
 * PORT_COUNT is not a valid operational port.
 */
typedef enum
{
    UART_TRANSPORT_PORT_UPSTREAM_RS485 = 0,
    UART_TRANSPORT_PORT_DOWNSTREAM_RS485,
    UART_TRANSPORT_PORT_DAISY_CHAIN,
    UART_TRANSPORT_PORT_COUNT

} UART_Transport_Port_t;

/**
 * @brief Asynchronous transfer mechanism.
 */
typedef enum
{
    UART_TRANSPORT_MODE_NONE = 0,
    UART_TRANSPORT_MODE_DMA,
    UART_TRANSPORT_MODE_INTERRUPT

} UART_Transport_Mode_t;

/**
 * @brief Result of a transport API operation.
 *
 * OK indicates successful completion of the API operation.
 * For asynchronous submission, OK does not indicate that
 * physical transmission has completed.
 */
typedef enum
{
    UART_TRANSPORT_OK = 0,
    UART_TRANSPORT_INVALID_ARGUMENT,
    UART_TRANSPORT_INVALID_PORT,
    UART_TRANSPORT_NOT_INITIALIZED,
    UART_TRANSPORT_NOT_AVAILABLE,
    UART_TRANSPORT_INVALID_STATE,
    UART_TRANSPORT_BUSY,
    UART_TRANSPORT_NO_SPACE,
    UART_TRANSPORT_NO_DATA,
    UART_TRANSPORT_TIMEOUT,
    UART_TRANSPORT_HARDWARE_ERROR,
    UART_TRANSPORT_ABORTED,
    UART_TRANSPORT_INTERNAL_ERROR

} UART_Transport_Result_t;

/**
 * @brief Independent receive operation state.
 *
 * DATA_PENDING means completed staging data remains owned
 * by the main-context consumer.
 *
 * ABORTING retains staging ownership until abort completion
 * has been confirmed.
 *
 * FAULT requires explicit recovery.
 */
typedef enum
{
    UART_TRANSPORT_RX_STOPPED = 0,
    UART_TRANSPORT_RX_ARMED,
    UART_TRANSPORT_RX_DATA_PENDING,
    UART_TRANSPORT_RX_ABORTING,
    UART_TRANSPORT_RX_FAULT

} UART_Transport_RxState_t;

/**
 * @brief Independent transmit operation state.
 *
 * ACTIVE retains staging ownership until UART transmission
 * completion or confirmed abort.
 *
 * DMA completion alone is not sufficient to release staging.
 * FAULT requires explicit recovery.
 */
typedef enum
{
    UART_TRANSPORT_TX_STOPPED = 0,
    UART_TRANSPORT_TX_IDLE,
    UART_TRANSPORT_TX_ACTIVE,
    UART_TRANSPORT_TX_ABORTING,
    UART_TRANSPORT_TX_FAULT

} UART_Transport_TxState_t;

/**
 * @brief Hardware-independent receive event type.
 *
 * IDLE and COMPLETE may indicate terminal reception events
 * under the configured normal-mode reception strategy.
 *
 * HALF is not a terminal event.
 * IDLE does not imply a protocol frame boundary.
 */
typedef enum
{
    UART_TRANSPORT_RX_EVENT_NONE = 0,
    UART_TRANSPORT_RX_EVENT_IDLE,
    UART_TRANSPORT_RX_EVENT_COMPLETE,
    UART_TRANSPORT_RX_EVENT_HALF

} UART_Transport_RxEvent_t;

/**
 * @brief Transport error bitmask.
 *
 * These values are independent of STM32 HAL error values.
 * The BSP adapter must translate hardware error information.
 */
typedef uint32_t UART_Transport_ErrorFlags_t;

#define UART_TRANSPORT_ERROR_NONE          UINT32_C(0)
#define UART_TRANSPORT_ERROR_PARITY        (UINT32_C(1) << 0)
#define UART_TRANSPORT_ERROR_FRAMING       (UINT32_C(1) << 1)
#define UART_TRANSPORT_ERROR_NOISE         (UINT32_C(1) << 2)
#define UART_TRANSPORT_ERROR_OVERRUN       (UINT32_C(1) << 3)
#define UART_TRANSPORT_ERROR_DMA           (UINT32_C(1) << 4)
#define UART_TRANSPORT_ERROR_RX_OVERFLOW   (UINT32_C(1) << 5)
#define UART_TRANSPORT_ERROR_EVENT_LOSS    (UINT32_C(1) << 6)
#define UART_TRANSPORT_ERROR_INVALID_EVENT (UINT32_C(1) << 7)
#define UART_TRANSPORT_ERROR_RX_TIMEOUT    (UINT32_C(1) << 8)
#define UART_TRANSPORT_ERROR_TX_TIMEOUT    (UINT32_C(1) << 9)
#define UART_TRANSPORT_ERROR_ABORT_FAILED  (UINT32_C(1) << 10)
#define UART_TRANSPORT_ERROR_START_FAILED  (UINT32_C(1) << 11)
#define UART_TRANSPORT_ERROR_UNKNOWN_HW    (UINT32_C(1) << 12)
#define UART_TRANSPORT_ERROR_INTERNAL      (UINT32_C(1) << 13)

/**
 * @brief Cumulative per-port transport statistics.
 *
 * Counters are maintained by the main context.
 * Counters saturate at UINT32_MAX instead of wrapping.
 *
 * rx_received_bytes counts validated completed RX data.
 * rx_enqueued_bytes counts bytes accepted by the RX ring.
 * rx_read_bytes counts bytes delivered to callers.
 * rx_dropped_bytes counts known dropped RX bytes.
 *
 * tx_accepted_bytes counts bytes accepted from callers.
 * tx_completed_bytes counts bytes belonging to successfully
 * completed UART transmissions.
 *
 * tx_discarded_bytes counts accepted bytes discarded by
 * software without successful transmission completion.
 * It does not establish the physical number of bytes sent
 * before an abort or hardware error.
 *
 * Hardware losses that cannot be measured in bytes are
 * represented by error counters rather than fabricated
 * byte counts.
 */
typedef struct
{
    uint32_t rx_received_bytes;
    uint32_t rx_enqueued_bytes;
    uint32_t rx_read_bytes;
    uint32_t rx_dropped_bytes;

    uint32_t rx_idle_events;
    uint32_t rx_complete_events;
    uint32_t rx_half_events;
    uint32_t rx_overflow_events;
    uint32_t rx_rearm_failures;

    uint32_t tx_accepted_bytes;
    uint32_t tx_completed_bytes;
    uint32_t tx_discarded_bytes;

    uint32_t tx_started_operations;
    uint32_t tx_completed_operations;
    uint32_t tx_aborted_operations;
    uint32_t tx_rejected_requests;
    uint32_t tx_start_failures;

    uint32_t parity_errors;
    uint32_t framing_errors;
    uint32_t noise_errors;
    uint32_t overrun_errors;
    uint32_t dma_errors;
    uint32_t unknown_hardware_errors;

    uint32_t rx_timeouts;
    uint32_t tx_timeouts;
    uint32_t abort_failures;
    uint32_t invalid_events;
    uint32_t lost_events;
    uint32_t recovery_attempts;
    uint32_t recovery_failures;

} UART_Transport_Statistics_t;

/**
 * @brief Main-context snapshot of a logical port.
 *
 * initialized and available are independent conditions.
 *
 * Ring occupancy does not include bytes already moved
 * into staging storage.
 *
 * error_flags contains latched transport error conditions.
 * last_result describes the latest recorded operation
 * result, not necessarily the physical TX result.
 *
 * The snapshot must not expose internal storage pointers
 * or STM32 HAL handles.
 */
typedef struct
{
    UART_Transport_Port_t port;

    bool initialized;
    bool available;

    UART_Transport_Mode_t rx_mode;
    UART_Transport_Mode_t tx_mode;

    UART_Transport_RxState_t rx_state;
    UART_Transport_TxState_t tx_state;

    size_t rx_used;
    size_t rx_free;

    size_t tx_used;
    size_t tx_free;

    UART_Transport_ErrorFlags_t error_flags;
    UART_Transport_Result_t last_result;

} UART_Transport_Status_t;

#ifdef __cplusplus
}
#endif

#endif /* ARETE_UART_TRANSPORT_TYPES_H */
