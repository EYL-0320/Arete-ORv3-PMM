#include "modbus_tx_guard.h"

#include <string.h>

void Modbus_TxGuard_Init(
    Modbus_TxGuard_t *guard)
{
    if (guard != NULL)
    {
        memset(guard, 0, sizeof(*guard));
        guard->state = MODBUS_TX_GUARD_IDLE;
    }
}

void Modbus_TxGuard_Invalidate(
    Modbus_TxGuard_t *guard)
{
    if (guard != NULL)
    {
        guard->state = MODBUS_TX_GUARD_QUARANTINED;
    }
}

Modbus_Result_t Modbus_TxGuard_Begin(
    Modbus_TxGuard_t *guard,
    UART_Transport_TxToken_t token,
    uint32_t now_us,
    uint32_t timeout_us)
{
    if ((guard == NULL) ||
        (token == 0U) ||
        (timeout_us == 0U) ||
        (timeout_us > (uint32_t)INT32_MAX))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (guard->state != MODBUS_TX_GUARD_IDLE)
    {
        return MODBUS_BUSY;
    }

    guard->token = token;
    guard->started_us = now_us;
    guard->timeout_us = timeout_us;
    guard->state = MODBUS_TX_GUARD_WAIT;

    return MODBUS_OK;
}

Modbus_Result_t Modbus_TxGuard_Process(
    Modbus_TxGuard_t *guard,
    uint32_t now_us)
{
    if (guard == NULL)
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    switch (guard->state)
    {
        case MODBUS_TX_GUARD_IDLE:
            return MODBUS_NO_DATA;

        case MODBUS_TX_GUARD_COMPLETE:
            return MODBUS_OK;

        case MODBUS_TX_GUARD_QUARANTINED:
            return MODBUS_TRANSPORT_ERROR;

        case MODBUS_TX_GUARD_WAIT:

            if ((now_us - guard->started_us) >=
                guard->timeout_us)
            {
                Modbus_TxGuard_Invalidate(guard);
                return MODBUS_TIMEOUT;
            }

            return MODBUS_BUSY;

        default:
            Modbus_TxGuard_Invalidate(guard);
            return MODBUS_INVALID_STATE;
    }
}

Modbus_Result_t Modbus_TxGuard_Complete(
    Modbus_TxGuard_t *guard,
    UART_Transport_TxToken_t token,
    uint32_t completed_us)
{
    if (guard == NULL)
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (guard->state != MODBUS_TX_GUARD_WAIT)
    {
        return MODBUS_INVALID_STATE;
    }

    if (token != guard->token)
    {
        Modbus_TxGuard_Invalidate(guard);
        return MODBUS_TRANSPORT_ERROR;
    }

    const Modbus_Result_t result =
        Modbus_TxGuard_Process(
            guard,
            completed_us);

    if (result != MODBUS_BUSY)
    {
        return result;
    }

    guard->state = MODBUS_TX_GUARD_COMPLETE;

    return MODBUS_OK;
}

Modbus_Result_t Modbus_TxGuard_Reset(
    Modbus_TxGuard_t *guard,
    bool quiescent,
    bool stale_data_isolated)
{
    if (guard == NULL)
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if ((guard->state == MODBUS_TX_GUARD_WAIT) ||
        !quiescent ||
        !stale_data_isolated)
    {
        return MODBUS_BUSY;
    }

    Modbus_TxGuard_Init(guard);

    return MODBUS_OK;
}