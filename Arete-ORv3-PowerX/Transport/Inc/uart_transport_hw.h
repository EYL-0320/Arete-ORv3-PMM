#ifndef ARETE_UART_TRANSPORT_HW_H
#define ARETE_UART_TRANSPORT_HW_H

#include "uart_transport_types.h"
#include "uart_transport_event.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Internal transport hardware interface.
 *
 * Main-context only.
 * No HAL types are exposed through this header.
 *
 * The caller owns operation state and serialization.
 * The caller must establish ACTIVE/ABORTING state
 * before calling asynchronous operations.
 *
 * No scheduling, automatic TX, retry, or RX rearm.
 * Successful requests do not release staging ownership.
 */

typedef struct
{
    bool rx_ready;
    bool tx_ready;
} UART_Transport_HW_State_t;

bool UART_Transport_HW_IsAvailable(
    UART_Transport_Port_t port);

UART_Transport_Result_t UART_Transport_HW_StartRx(
    UART_Transport_Port_t port,
    uint8_t *buffer,
    size_t length);

UART_Transport_Result_t UART_Transport_HW_StartTx(
    UART_Transport_Port_t port,
    const uint8_t *buffer,
    size_t length);

UART_Transport_Result_t UART_Transport_HW_AbortRx(
    UART_Transport_Port_t port);

UART_Transport_Result_t UART_Transport_HW_AbortTx(
    UART_Transport_Port_t port);

/*
 * Diagnostic readiness snapshot only.
 * Not a completion or buffer-release indication.
 */
UART_Transport_Result_t UART_Transport_HW_GetState(
    UART_Transport_Port_t port,
    UART_Transport_HW_State_t *state);

UART_Transport_Result_t UART_Transport_HW_GetError(
    UART_Transport_Port_t port,
    UART_Transport_ErrorFlags_t *errors);

typedef struct
{
    size_t pending;
    uint32_t dropped;
    bool overflow;
} UART_Transport_HW_EventStatus_t;

bool UART_Transport_HW_PopEvent(
    UART_Transport_Port_t port,
    UART_Transport_Event_t *event);

bool UART_Transport_HW_GetEventStatus(
    UART_Transport_Port_t port,
    UART_Transport_HW_EventStatus_t *status);

UART_Transport_ErrorFlags_t UART_Transport_HW_MapError(
    uint32_t error);


/*
 * Diagnostic snapshot only.
 * Hardware quiescence alone does not release buffer ownership.
 */
typedef struct
{
    bool rx_quiet;
    bool tx_quiet;
    bool tx_wire_idle;
} UART_Transport_HW_Quiescence_t;

bool UART_Transport_HW_GetQuiescence(
    UART_Transport_Port_t port,
    UART_Transport_HW_Quiescence_t *snapshot);

/*
 * Requires successful BSP timer initialization.
 * Timer wraps at UINT32_MAX.
 */
uint32_t UART_Transport_HW_GetTimeUs(void);

/*
 * Main-context only.
 * Caller must prove terminal operation state,
 * hardware quiescence and absence of late callbacks.
 * This function does not stop hardware.
 */
bool UART_Transport_HW_ResetEvents(
    UART_Transport_Port_t port);

/*
 * Main-context IRQ diagnostic.
 * Does not clear or disable any dedicated IRQ.
 */
bool UART_Transport_HW_CheckIrqIdle(
    UART_Transport_Port_t port);

/*
 * Read-only recovery eligibility snapshot.
 *
 * Requires hardware quiescence, TX wire idle,
 * dedicated IRQ idle and an empty non-overflowed
 * event queue.
 *
 * Does not release ownership, clear errors,
 * reset queues or start hardware.
 *
 * A true result is not a complete late-callback
 * exclusion guarantee.
 */
bool UART_Transport_HW_CheckRecoveryBarrier(
    UART_Transport_Port_t port);

/*
 * Directional operation eligibility snapshots.
 * RS485 requires both directions to be quiescent.
 * Daisy chain requires only the selected direction.
 *
 * Shared USART IRQ activity may temporarily defer
 * either direction. No IRQ or event is cleared.
 */
bool UART_Transport_HW_CheckRxBarrier(
    UART_Transport_Port_t port);

bool UART_Transport_HW_CheckTxBarrier(
    UART_Transport_Port_t port);

#ifdef __cplusplus
}
#endif

#endif /* ARETE_UART_TRANSPORT_HW_H */
