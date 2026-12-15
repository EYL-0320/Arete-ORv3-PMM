#ifndef MODBUS_CLIENT_RUNTIME_H
#define MODBUS_CLIENT_RUNTIME_H

#include "uart_transport_tx_token.h"
#include "modbus_client.h"
#include "modbus_transport_binding.h"

/*
 * Main-context software transaction coordinator.
 *
 * The caller must establish exclusive ownership,
 * quiescence and stale-event isolation before Init.
 *
 * Begin prepares a request but does not submit it.
 * The caller must explicitly submit the request.
 * Any failed or ambiguous submission must invalidate
 * this runtime.
 *
 * This module never accesses UART hardware.
 */

typedef struct
{
    Modbus_Client_t client;
    Modbus_TransportBinding_t *binding;
    UART_Transport_TxToken_t active_token;
    bool initialized;
    bool fault;
} Modbus_ClientRuntime_t;

bool Modbus_ClientRuntime_Init(
    Modbus_ClientRuntime_t *runtime,
    Modbus_TransportBinding_t *binding,
    bool quiescent,
    bool stale_data_isolated);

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
    size_t *written);

Modbus_Result_t Modbus_ClientRuntime_CompleteTx(
    Modbus_ClientRuntime_t *runtime,
    UART_Transport_TxToken_t token,
    uint32_t completed_us);

Modbus_Result_t Modbus_ClientRuntime_AcceptResponse(
    Modbus_ClientRuntime_t *runtime,
    const uint8_t *frame,
    size_t length,
    uint32_t now_us);

Modbus_Result_t Modbus_ClientRuntime_Process(
    Modbus_ClientRuntime_t *runtime,
    uint32_t now_us);

void Modbus_ClientRuntime_Invalidate(
    Modbus_ClientRuntime_t *runtime);

Modbus_Result_t Modbus_ClientRuntime_Reset(
    Modbus_ClientRuntime_t *runtime,
    bool quiescent,
    bool stale_data_isolated);

#endif