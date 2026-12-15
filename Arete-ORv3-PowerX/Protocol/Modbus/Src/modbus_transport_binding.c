#include "modbus_transport_binding.h"

#include <string.h>

static bool valid(
    const Modbus_TransportBinding_t *binding)
{
    return (binding != NULL) &&
        binding->initialized;
}

static Modbus_Result_t require_enabled(
    const Modbus_TransportBinding_t *binding)
{
    if (!valid(binding))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (binding->state == MODBUS_BINDING_FAULT)
    {
        return MODBUS_TRANSPORT_ERROR;
    }

    if (binding->state != MODBUS_BINDING_ENABLED)
    {
        return MODBUS_INVALID_STATE;
    }

    return MODBUS_OK;
}

bool Modbus_TransportBinding_Init(
    Modbus_TransportBinding_t *binding,
    UART_Transport_Port_t port,
    const Modbus_Timing_t *timing)
{
    if ((binding == NULL) ||
        (timing == NULL) ||
        (timing->t15_us == 0U) ||
        (timing->t35_us <= timing->t15_us))
    {
        return false;
    }

    if ((port != UART_TRANSPORT_PORT_UPSTREAM_RS485) &&
        (port != UART_TRANSPORT_PORT_DOWNSTREAM_RS485))
    {
        return false;
    }

    const Modbus_Timing_t copy = *timing;

    memset(binding, 0, sizeof(*binding));

    if (!Modbus_FrameAssembler_Init(
            &binding->assembler, &copy))
    {
        return false;
    }

    Modbus_TxGuard_Init(&binding->tx_guard);

    binding->port = port;
    binding->state = MODBUS_BINDING_DISABLED;
    binding->initialized = true;

    return true;
}

Modbus_Result_t Modbus_TransportBinding_Enable(
    Modbus_TransportBinding_t *binding,
    const Modbus_BindingCapabilities_t *capabilities)
{
    if (!valid(binding) || (capabilities == NULL))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (binding->state != MODBUS_BINDING_DISABLED)
    {
        return MODBUS_INVALID_STATE;
    }

    if (!capabilities->rx_wire_timing ||
        !capabilities->tx_completion_token ||
        !capabilities->tx_completion_timestamp ||
        !capabilities->exclusive_port_owner)
    {
        return MODBUS_UNSUPPORTED;
    }

    binding->state = MODBUS_BINDING_ENABLED;

    return MODBUS_OK;
}

void Modbus_TransportBinding_Invalidate(
    Modbus_TransportBinding_t *binding)
{
    if (valid(binding))
    {
        Modbus_FrameAssembler_Invalidate(
            &binding->assembler);

        Modbus_TxGuard_Invalidate(
            &binding->tx_guard);

        binding->state = MODBUS_BINDING_FAULT;
    }
}

static Modbus_Result_t check_rx_result(
    Modbus_TransportBinding_t *binding,
    Modbus_Result_t result)
{
    if (binding->assembler.fault ||
        (result == MODBUS_TRANSPORT_ERROR))
    {
        Modbus_TransportBinding_Invalidate(binding);
    }

    return result;
}

Modbus_Result_t Modbus_TransportBinding_PushRxByte(
    Modbus_TransportBinding_t *binding,
    uint8_t byte,
    uint32_t wire_silence_us)
{
    const Modbus_Result_t state =
        require_enabled(binding);

    if (state != MODBUS_OK)
    {
        return state;
    }

    const Modbus_Result_t result =
        Modbus_FrameAssembler_PushByte(
            &binding->assembler,
            byte,
            wire_silence_us);

    return check_rx_result(binding, result);
}

Modbus_Result_t Modbus_TransportBinding_NotifySilence(
    Modbus_TransportBinding_t *binding,
    uint32_t wire_silence_us)
{
    const Modbus_Result_t state =
        require_enabled(binding);

    if (state != MODBUS_OK)
    {
        return state;
    }

    const Modbus_Result_t result =
        Modbus_FrameAssembler_NotifySilence(
            &binding->assembler,
            wire_silence_us);

    return check_rx_result(binding, result);
}

Modbus_Result_t Modbus_TransportBinding_TakeFrame(
    Modbus_TransportBinding_t *binding,
    uint8_t *output,
    size_t capacity,
    size_t *written)
{
    const Modbus_Result_t state =
        require_enabled(binding);

    if (state != MODBUS_OK)
    {
        return state;
    }

    const Modbus_Result_t result =
        Modbus_FrameAssembler_Take(
            &binding->assembler,
            output,
            capacity,
            written);

    return check_rx_result(binding, result);
}

Modbus_Result_t Modbus_TransportBinding_BeginTx(
    Modbus_TransportBinding_t *binding,
    UART_Transport_TxToken_t token,
    uint32_t now_us,
    uint32_t timeout_us)
{
    const Modbus_Result_t state =
        require_enabled(binding);

    if (state != MODBUS_OK)
    {
        return state;
    }

    /*
     * Tokens must increase monotonically within
     * one binding lifetime. No silent token wrap.
     */
    if ((token == 0U) ||
        (token <= binding->last_token))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    const Modbus_Result_t result =
        Modbus_TxGuard_Begin(
            &binding->tx_guard,
            token,
            now_us,
            timeout_us);

    if (result == MODBUS_OK)
    {
        binding->last_token = token;
    }

    return result;
}

Modbus_Result_t Modbus_TransportBinding_CompleteTx(
    Modbus_TransportBinding_t *binding,
    UART_Transport_TxToken_t token,
    uint32_t completed_us)
{
    const Modbus_Result_t state =
        require_enabled(binding);

    if (state != MODBUS_OK)
    {
        return state;
    }

    const Modbus_Result_t result =
        Modbus_TxGuard_Complete(
            &binding->tx_guard,
            token,
            completed_us);

    if (result != MODBUS_OK)
    {
        Modbus_TransportBinding_Invalidate(binding);
    }

    return result;
}

Modbus_Result_t Modbus_TransportBinding_Process(
    Modbus_TransportBinding_t *binding,
    uint32_t now_us)
{
    const Modbus_Result_t state =
        require_enabled(binding);

    if (state != MODBUS_OK)
    {
        return state;
    }

    const Modbus_Result_t result =
        Modbus_TxGuard_Process(
            &binding->tx_guard,
            now_us);

    if (binding->tx_guard.state ==
        MODBUS_TX_GUARD_QUARANTINED)
    {
        Modbus_TransportBinding_Invalidate(binding);
    }

    return result;
}

Modbus_Result_t Modbus_TransportBinding_ResetTx(
    Modbus_TransportBinding_t *binding,
    bool quiescent,
    bool stale_data_isolated)
{
    const Modbus_Result_t state =
        require_enabled(binding);

    if (state != MODBUS_OK)
    {
        return state;
    }

    return Modbus_TxGuard_Reset(
        &binding->tx_guard,
        quiescent,
        stale_data_isolated);
}