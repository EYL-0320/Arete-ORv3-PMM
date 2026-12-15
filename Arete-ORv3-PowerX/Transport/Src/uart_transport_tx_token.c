#include "uart_transport_tx_token.h"

#include <stddef.h>

static bool matches(
    const UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t token)
{
    return (tracker != NULL) &&
           (token != UART_TRANSPORT_TX_TOKEN_INVALID) &&
           (tracker->current.token == token) &&
           (tracker->current.state !=
                UART_TRANSPORT_TX_TOKEN_IDLE);
}

void UART_Transport_TxToken_Init(
    UART_Transport_TxTokenTracker_t *tracker)
{
    if (tracker == NULL)
    {
        return;
    }

    *tracker = (UART_Transport_TxTokenTracker_t){0};
}

bool UART_Transport_TxToken_Begin(
    UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t *token)
{
    if ((tracker == NULL) ||
        (token == NULL) ||
        (tracker->current.state !=
            UART_TRANSPORT_TX_TOKEN_IDLE) ||
        (tracker->sequence == UINT64_MAX))
    {
        return false;
    }

    tracker->sequence++;

    tracker->current.token = tracker->sequence;
    tracker->current.state =
        UART_TRANSPORT_TX_TOKEN_PENDING;
    tracker->current.timestamp_us = 0U;

    *token = tracker->current.token;

    return true;
}

static bool finish(
    UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t token,
    uint32_t timestamp_us,
    UART_Transport_TxTokenState_t state)
{
    if (!matches(tracker, token) ||
        (tracker->current.state !=
            UART_TRANSPORT_TX_TOKEN_PENDING))
    {
        return false;
    }

    tracker->current.timestamp_us = timestamp_us;
    tracker->current.state = state;

    return true;
}

bool UART_Transport_TxToken_Complete(
    UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t token,
    uint32_t timestamp_us)
{
    return finish(
        tracker,
        token,
        timestamp_us,
        UART_TRANSPORT_TX_TOKEN_COMPLETE);
}

bool UART_Transport_TxToken_Fail(
    UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t token,
    uint32_t timestamp_us)
{
    return finish(
        tracker,
        token,
        timestamp_us,
        UART_TRANSPORT_TX_TOKEN_FAILED);
}

bool UART_Transport_TxToken_Get(
    const UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t token,
    UART_Transport_TxTokenResult_t *result)
{
    if ((result == NULL) || !matches(tracker, token))
    {
        return false;
    }

    *result = tracker->current;

    return true;
}

bool UART_Transport_TxToken_Release(
    UART_Transport_TxTokenTracker_t *tracker,
    UART_Transport_TxToken_t token)
{
    if (!matches(tracker, token))
    {
        return false;
    }

    if ((tracker->current.state !=
            UART_TRANSPORT_TX_TOKEN_COMPLETE) &&
        (tracker->current.state !=
            UART_TRANSPORT_TX_TOKEN_FAILED))
    {
        return false;
    }

    tracker->current =
        (UART_Transport_TxTokenResult_t){0};

    return true;
}