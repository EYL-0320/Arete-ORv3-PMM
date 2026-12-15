#ifndef ARETE_UART_TRANSPORT_TX_TOKEN_H
#define ARETE_UART_TRANSPORT_TX_TOKEN_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t UART_Transport_TxToken_t;

#define UART_TRANSPORT_TX_TOKEN_INVALID UINT64_C(0)

typedef enum
{
    UART_TRANSPORT_TX_TOKEN_IDLE = 0,
    UART_TRANSPORT_TX_TOKEN_PENDING,
    UART_TRANSPORT_TX_TOKEN_COMPLETE,
    UART_TRANSPORT_TX_TOKEN_FAILED
} UART_Transport_TxTokenState_t;

typedef struct
{
    UART_Transport_TxToken_t token;
    UART_Transport_TxTokenState_t state;
    uint32_t timestamp_us;
} UART_Transport_TxTokenResult_t;

/*
 * Caller-owned, main-context-only state.
 *
 * One outstanding operation per instance.
 * Initialize once before use.
 * Do not reinitialize while old operations or events
 * can still exist.
 *
 * Token identity is local to this instance and lifetime.
 * Tokens are never reused after counter exhaustion.
 * Terminal results remain until explicit release.
 *
 * This module does not own UART hardware or IRQs.
 * The caller must establish event provenance and
 * hardware quiescence before completing or releasing
 * an operation.
 */
typedef struct
{
    UART_Transport_TxToken_t sequence;
    UART_Transport_TxTokenResult_t current;
} UART_Transport_TxTokenTracker_t;

void UART_Transport_TxToken_Init(
    UART_Transport_TxTokenTracker_t *tracker);

bool UART_Transport_TxToken_Begin(
    UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t *token);

bool UART_Transport_TxToken_Complete(
    UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t token,
    uint32_t timestamp_us);

bool UART_Transport_TxToken_Fail(
    UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t token,
    uint32_t timestamp_us);

bool UART_Transport_TxToken_Get(
    const UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t token,
    UART_Transport_TxTokenResult_t *result);

bool UART_Transport_TxToken_Release(
    UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t token);

#ifdef __cplusplus
}
#endif

#endif