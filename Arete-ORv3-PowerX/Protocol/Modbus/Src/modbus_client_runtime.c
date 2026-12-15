#include "modbus_client_runtime.h"

static Modbus_Result_t runtime_check(
    const Modbus_ClientRuntime_t *runtime)
{
    if ((runtime == NULL) ||
        (!runtime->initialized) ||
        (runtime->binding == NULL))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (runtime->fault ||
        (runtime->binding->state != MODBUS_BINDING_ENABLED))
    {
        return MODBUS_TRANSPORT_ERROR;
    }

    return MODBUS_OK;
}

bool Modbus_ClientRuntime_Init(
    Modbus_ClientRuntime_t *runtime,
    Modbus_TransportBinding_t *binding,
    bool quiescent,
    bool stale_data_isolated)
{
    if ((runtime == NULL) ||
        (binding == NULL) ||
        (!binding->initialized) ||
        (binding->state != MODBUS_BINDING_ENABLED) ||
        (binding->tx_guard.state != MODBUS_TX_GUARD_IDLE) ||
        (!quiescent) ||
        (!stale_data_isolated))
    {
        return false;
    }

    Modbus_Client_Init(&runtime->client);

    runtime->binding = binding;
    runtime->active_token = 0U;
    runtime->initialized = true;
    runtime->fault = false;

    return true;
}

void Modbus_ClientRuntime_Invalidate(
    Modbus_ClientRuntime_t *runtime)
{
    if ((runtime == NULL) || (!runtime->initialized))
    {
        return;
    }

    runtime->fault = true;

    Modbus_Client_NotifyTransportError(&runtime->client);

    Modbus_TransportBinding_Invalidate(runtime->binding);
}

Modbus_Result_t Modbus_ClientRuntime_Begin(
    Modbus_ClientRuntime_t *runtime,
    UART_Transport_TxToken_t token,
    uint32_t now_us,
    uint32_t tx_timeout_us,
    uint32_t response_timeout_us,
    uint8_t address,
    uint8_t function,
    uint16_t start_register,
    uint16_t quantity,
    const uint16_t *values,
    uint8_t *output,
    size_t capacity,
    size_t *written)
{
    Modbus_Result_t result = runtime_check(runtime);

    if (result != MODBUS_OK)
    {
        return result;
    }

    if (written == NULL)
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    *written = 0U;

    if ((runtime->client.state != MODBUS_CLIENT_IDLE) ||
        (runtime->active_token != 0U) ||
        (runtime->binding->tx_guard.state != MODBUS_TX_GUARD_IDLE))
    {
        return MODBUS_INVALID_STATE;
    }

    if ((token == 0U) ||
        (token <= runtime->binding->last_token) ||
        (tx_timeout_us == 0U) ||
        (tx_timeout_us > (uint32_t)INT32_MAX))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    result = Modbus_Client_Begin(
        &runtime->client,
        address,
        function,
        start_register,
        quantity,
        values,
        response_timeout_us,
        output,
        capacity,
        written);

    if (result != MODBUS_OK)
    {
        return result;
    }

    result = Modbus_TransportBinding_BeginTx(
        runtime->binding,
        token,
        now_us,
        tx_timeout_us);

    if (result != MODBUS_OK)
    {
        *written = 0U;

        Modbus_ClientRuntime_Invalidate(runtime);

        return result;
    }

    runtime->active_token = token;

    return MODBUS_OK;
}

Modbus_Result_t Modbus_ClientRuntime_CompleteTx(
    Modbus_ClientRuntime_t *runtime,
    UART_Transport_TxToken_t token,
    uint32_t completed_us)
{
    Modbus_Result_t result = runtime_check(runtime);

    if (result != MODBUS_OK)
    {
        return result;
    }

    if ((runtime->client.state != MODBUS_CLIENT_WAIT_TX_COMPLETE) ||
        (token != runtime->active_token) ||
        (token == 0U))
    {
        Modbus_ClientRuntime_Invalidate(runtime);

        return MODBUS_TRANSPORT_ERROR;
    }

    result = Modbus_TransportBinding_CompleteTx(
        runtime->binding,
        token,
        completed_us);

    if (result != MODBUS_OK)
    {
        Modbus_ClientRuntime_Invalidate(runtime);

        return result;
    }

    result = Modbus_Client_NotifyTxComplete(
        &runtime->client,
        completed_us);

    if (runtime->client.state != MODBUS_CLIENT_WAIT_RESPONSE)
    {
        Modbus_ClientRuntime_Invalidate(runtime);

        return MODBUS_TRANSPORT_ERROR;
    }

    return result;
}

Modbus_Result_t Modbus_ClientRuntime_AcceptResponse(
    Modbus_ClientRuntime_t *runtime,
    const uint8_t *frame,
    size_t length,
    uint32_t now_us)
{
    Modbus_Result_t result = runtime_check(runtime);

    if (result != MODBUS_OK)
    {
        return result;
    }

    if (runtime->client.state != MODBUS_CLIENT_WAIT_RESPONSE)
    {
        return MODBUS_INVALID_STATE;
    }

    return Modbus_Client_AcceptResponse(
        &runtime->client,
        frame,
        length,
        now_us);
}

Modbus_Result_t Modbus_ClientRuntime_Process(
    Modbus_ClientRuntime_t *runtime,
    uint32_t now_us)
{
    Modbus_Result_t result = runtime_check(runtime);

    if (result != MODBUS_OK)
    {
        if (result == MODBUS_TRANSPORT_ERROR)
        {
            Modbus_ClientRuntime_Invalidate(runtime);
        }

        return result;
    }

    if (runtime->client.state == MODBUS_CLIENT_WAIT_TX_COMPLETE)
    {
        result = Modbus_TransportBinding_Process(
            runtime->binding,
            now_us);

        if (result != MODBUS_BUSY)
        {
            Modbus_ClientRuntime_Invalidate(runtime);

            return (result == MODBUS_TIMEOUT) ?
                MODBUS_TIMEOUT : MODBUS_TRANSPORT_ERROR;
        }

        return MODBUS_BUSY;
    }

    return Modbus_Client_Process(
        &runtime->client,
        now_us);
}

Modbus_Result_t Modbus_ClientRuntime_Reset(
    Modbus_ClientRuntime_t *runtime,
    bool quiescent,
    bool stale_data_isolated)
{
    Modbus_Result_t result = runtime_check(runtime);

    if (result != MODBUS_OK)
    {
        return result;
    }

    if ((!quiescent) || (!stale_data_isolated) ||
        (runtime->client.state == MODBUS_CLIENT_WAIT_TX_COMPLETE) ||
        (runtime->client.state == MODBUS_CLIENT_WAIT_RESPONSE))
    {
        return MODBUS_INVALID_STATE;
    }

    /*
     * Do not reuse a binding containing pending or partial
     * RX data. Recovery requires a new qualified session.
     */
    if ((runtime->binding->assembler.active_length != 0U) ||
        (runtime->binding->assembler.ready_length != 0U) ||
        (runtime->binding->assembler.dropping))
    {
        Modbus_ClientRuntime_Invalidate(runtime);

        return MODBUS_TRANSPORT_ERROR;
    }

    result = Modbus_TransportBinding_ResetTx(
        runtime->binding,
        quiescent,
        stale_data_isolated);

    if (result != MODBUS_OK)
    {
        return result;
    }

    Modbus_Client_Init(&runtime->client);

    runtime->active_token = 0U;

    return MODBUS_OK;
}