#include "modbus_rx_adapter.h"

bool Modbus_RxAdapter_Init(
    Modbus_RxAdapter_t *adapter,
    Modbus_TransportBinding_t *binding,
    uint32_t first_sequence)
{
    if ((adapter == NULL) ||
        (binding == NULL) ||
        (!binding->initialized) ||
        (binding->state != MODBUS_BINDING_ENABLED))
    {
        return false;
    }

    adapter->binding = binding;
    adapter->next_sequence = first_sequence;
    adapter->initialized = true;
    adapter->fault = false;

    return true;
}

void Modbus_RxAdapter_Invalidate(
    Modbus_RxAdapter_t *adapter)
{
    if ((adapter == NULL) || (!adapter->initialized))
    {
        return;
    }

    adapter->fault = true;
    Modbus_TransportBinding_Invalidate(adapter->binding);
}

Modbus_Result_t Modbus_RxAdapter_Accept(
    Modbus_RxAdapter_t *adapter,
    const Modbus_RxAdapterEvent_t *event)
{
    Modbus_Result_t result;

    if ((adapter == NULL) || (event == NULL) ||
        (!adapter->initialized) ||
        (adapter->binding == NULL))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (adapter->fault)
    {
        return MODBUS_TRANSPORT_ERROR;
    }

    if ((adapter->binding->state != MODBUS_BINDING_ENABLED) ||
        (event->port != adapter->binding->port) ||
        (event->sequence != adapter->next_sequence) ||
        (!event->timing_valid) ||
        (event->type == MODBUS_RX_ADAPTER_EVENT_LOSS))
    {
        Modbus_RxAdapter_Invalidate(adapter);
        return MODBUS_TRANSPORT_ERROR;
    }

    /*
     * Sequence wrap is intentional.
     * The provider must prevent ambiguous stale events.
     */
    adapter->next_sequence++;

    switch (event->type)
    {
        case MODBUS_RX_ADAPTER_EVENT_BYTE:
            result = Modbus_TransportBinding_PushRxByte(
                adapter->binding,
                event->byte,
                event->wire_silence_us);
            break;

        case MODBUS_RX_ADAPTER_EVENT_SILENCE:
            result = Modbus_TransportBinding_NotifySilence(
                adapter->binding,
                event->wire_silence_us);
            break;

        default:
            Modbus_RxAdapter_Invalidate(adapter);
            return MODBUS_TRANSPORT_ERROR;
    }

    if ((adapter->binding->state == MODBUS_BINDING_FAULT) ||
        (result == MODBUS_TRANSPORT_ERROR))
    {
        Modbus_RxAdapter_Invalidate(adapter);
    }

    /*
     * A frame-level error may be returned after the event
     * has already been consumed. Never replay the event.
     */
    return result;
}