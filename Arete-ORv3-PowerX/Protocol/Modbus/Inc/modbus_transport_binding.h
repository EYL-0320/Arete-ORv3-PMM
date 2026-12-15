#ifndef ARETE_MODBUS_TRANSPORT_BINDING_H
#define ARETE_MODBUS_TRANSPORT_BINDING_H

#include "uart_transport_tx_token.h"
#include "modbus_frame_assembler.h"
#include "modbus_tx_guard.h"
#include "uart_transport_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    MODBUS_BINDING_DISABLED = 0,
    MODBUS_BINDING_ENABLED,
    MODBUS_BINDING_FAULT

} Modbus_BindingState_t;

typedef struct
{
    bool rx_wire_timing;
    bool tx_completion_token;
    bool tx_completion_timestamp;
    bool exclusive_port_owner;

} Modbus_BindingCapabilities_t;

typedef struct
{
    UART_Transport_Port_t port;
    Modbus_BindingState_t state;

    Modbus_FrameAssembler_t assembler;
    Modbus_TxGuard_t tx_guard;

    UART_Transport_TxToken_t last_token;
    bool initialized;

} Modbus_TransportBinding_t;

/*
 * Main-context only.
 * Initialization does not access UART hardware.
 * Only upstream and downstream RS485 are supported.
 */
bool Modbus_TransportBinding_Init(
    Modbus_TransportBinding_t *binding,
    UART_Transport_Port_t port,
    const Modbus_Timing_t *timing);

/*
 * Capability flags must describe independently
 * verified providers, not assumed capabilities.
 *
 * This interface does not implement those providers.
 */
Modbus_Result_t Modbus_TransportBinding_Enable(
    Modbus_TransportBinding_t *binding,
    const Modbus_BindingCapabilities_t *capabilities);

Modbus_Result_t Modbus_TransportBinding_PushRxByte(
    Modbus_TransportBinding_t *binding,
    uint8_t byte,
    uint32_t wire_silence_us);

Modbus_Result_t Modbus_TransportBinding_NotifySilence(
    Modbus_TransportBinding_t *binding,
    uint32_t wire_silence_us);

Modbus_Result_t Modbus_TransportBinding_TakeFrame(
    Modbus_TransportBinding_t *binding,
    uint8_t *output,
    size_t capacity,
    size_t *written);

/*
 * Reserve a local TX token before external submission.
 * Does not submit or transmit UART data.
 */
Modbus_Result_t Modbus_TransportBinding_BeginTx(
    Modbus_TransportBinding_t *binding,
    UART_Transport_TxToken_t token,
    uint32_t now_us,
    uint32_t timeout_us);

Modbus_Result_t Modbus_TransportBinding_CompleteTx(
    Modbus_TransportBinding_t *binding,
    UART_Transport_TxToken_t token,
    uint32_t completed_us);

Modbus_Result_t Modbus_TransportBinding_Process(
    Modbus_TransportBinding_t *binding,
    uint32_t now_us);

Modbus_Result_t Modbus_TransportBinding_ResetTx(
    Modbus_TransportBinding_t *binding,
    bool quiescent,
    bool stale_data_isolated);

void Modbus_TransportBinding_Invalidate(
    Modbus_TransportBinding_t *binding);

#ifdef __cplusplus
}
#endif

#endif