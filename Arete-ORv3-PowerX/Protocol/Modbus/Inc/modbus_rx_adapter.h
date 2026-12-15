#ifndef MODBUS_RX_ADAPTER_H
#define MODBUS_RX_ADAPTER_H

#include "modbus_transport_binding.h"

/*
 * Main-context adapter.
 *
 * The provider must guarantee:
 * - exclusive port ownership;
 * - ordered, loss-detectable events;
 * - measured wire silence, not polling timestamps;
 * - stale event isolation before initialization.
 *
 * This adapter does not activate hardware.
 */

typedef enum
{
    MODBUS_RX_ADAPTER_EVENT_BYTE = 0,
    MODBUS_RX_ADAPTER_EVENT_SILENCE,
    MODBUS_RX_ADAPTER_EVENT_LOSS
} Modbus_RxAdapterEventType_t;

typedef struct
{
    UART_Transport_Port_t port;
    Modbus_RxAdapterEventType_t type;
    uint32_t sequence;
    uint32_t wire_silence_us;
    uint8_t byte;
    bool timing_valid;
} Modbus_RxAdapterEvent_t;

typedef struct
{
    Modbus_TransportBinding_t *binding;
    uint32_t next_sequence;
    bool initialized;
    bool fault;
} Modbus_RxAdapter_t;

bool Modbus_RxAdapter_Init(
    Modbus_RxAdapter_t *adapter,
    Modbus_TransportBinding_t *binding,
    uint32_t first_sequence);

Modbus_Result_t Modbus_RxAdapter_Accept(
    Modbus_RxAdapter_t *adapter,
    const Modbus_RxAdapterEvent_t *event);

void Modbus_RxAdapter_Invalidate(
    Modbus_RxAdapter_t *adapter);

#endif