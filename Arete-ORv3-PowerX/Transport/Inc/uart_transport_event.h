#ifndef ARETE_UART_TRANSPORT_EVENT_H
#define ARETE_UART_TRANSPORT_EVENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UART_TRANSPORT_EVENT_QUEUE_DEPTH 16U

typedef enum
{
    UART_TRANSPORT_EVENT_RX_IDLE = 0,
    UART_TRANSPORT_EVENT_RX_TC,
    UART_TRANSPORT_EVENT_RX_HT,
    UART_TRANSPORT_EVENT_TX_COMPLETE,
    UART_TRANSPORT_EVENT_RX_ABORT_COMPLETE,
    UART_TRANSPORT_EVENT_TX_ABORT_COMPLETE,
    UART_TRANSPORT_EVENT_ERROR,
    UART_TRANSPORT_EVENT_RX_UNKNOWN,
    UART_TRANSPORT_EVENT_TYPE_COUNT
} UART_Transport_EventType_t;

typedef struct
{
    UART_Transport_EventType_t type;
    uint16_t rx_size;
    uint32_t raw_error;

    /*
     * Event publication timestamp from the BSP timer.
     * This is not an exact wire-edge timestamp.
     * RX chunk timestamps do not establish RTU silence.
     */
    uint32_t timestamp_us;
} UART_Transport_Event_t;

/*
 * Caller-owned fixed-capacity queue.
 *
 * No internal locking.
 * Caller must serialize every access.
 * Zero initialization is a valid empty queue.
 *
 * Overflow is sticky until explicit reset.
 * Once overflowed, further pushes are rejected.
 *
 * Reset is permitted only after the producer is
 * quiescent and the consumer has handled the loss.
 */

typedef struct
{
    UART_Transport_Event_t entries[
        UART_TRANSPORT_EVENT_QUEUE_DEPTH];

    size_t head;
    size_t tail;
    size_t count;

    uint32_t dropped;
    bool overflow;
} UART_Transport_EventQueue_t;

void UART_Transport_EventQueue_Reset(
    UART_Transport_EventQueue_t *queue);

bool UART_Transport_EventQueue_Push(
    UART_Transport_EventQueue_t *queue,
    const UART_Transport_Event_t *event);

bool UART_Transport_EventQueue_Pop(
    UART_Transport_EventQueue_t *queue,
    UART_Transport_Event_t *event);

size_t UART_Transport_EventQueue_GetCount(
    const UART_Transport_EventQueue_t *queue);

bool UART_Transport_EventQueue_HasOverflow(
    const UART_Transport_EventQueue_t *queue);

uint32_t UART_Transport_EventQueue_GetDropped(
    const UART_Transport_EventQueue_t *queue);

#ifdef __cplusplus
}
#endif

#endif
