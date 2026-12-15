#ifndef ARETE_MODBUS_CLIENT_H
#define ARETE_MODBUS_CLIENT_H

#include "modbus_function.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    MODBUS_CLIENT_IDLE = 0,
    MODBUS_CLIENT_WAIT_TX_COMPLETE,
    MODBUS_CLIENT_WAIT_RESPONSE,
    MODBUS_CLIENT_COMPLETE,
    MODBUS_CLIENT_FAILED

} Modbus_ClientState_t;

/*
 * Caller-owned context, main-context access only.
 * Do not modify members directly.
 */
typedef struct
{
    Modbus_ClientState_t state;
    Modbus_Result_t result;

    uint8_t address;
    uint8_t function;

    uint16_t start_register;
    uint16_t quantity;
    uint16_t single_value;

    uint32_t started_us;
    uint32_t timeout_us;

    uint8_t exception_code;

    uint16_t values[MODBUS_MAX_READ_REGISTERS];
    size_t value_count;

} Modbus_Client_t;

void Modbus_Client_Init(Modbus_Client_t *client);

/*
 * Build one unicast request.
 * Does not transmit data.
 * values is required for FC06 and FC10.
 * FC03 requires values == NULL.
 * All input and output objects must not overlap.
 */
Modbus_Result_t Modbus_Client_Begin(
    Modbus_Client_t *client,
    uint8_t address,
    uint8_t function,
    uint16_t start_register,
    uint16_t quantity,
    const uint16_t *values,
    uint32_t timeout_us,
    uint8_t *output,
    size_t capacity,
    size_t *written);

/*
 * Notify confirmed wire-level TX completion.
 */
Modbus_Result_t Modbus_Client_NotifyTxComplete(
    Modbus_Client_t *client,
    uint32_t now_us);

/*
 * Accept a complete, externally framed RTU response.
 * Invalid or unrelated responses do not complete a transaction.
 */
Modbus_Result_t Modbus_Client_AcceptResponse(
    Modbus_Client_t *client,
    const uint8_t *frame,
    size_t length,
    uint32_t now_us);

Modbus_Result_t Modbus_Client_Process(
    Modbus_Client_t *client,
    uint32_t now_us);

Modbus_Result_t Modbus_Client_NotifyTransportError(
    Modbus_Client_t *client);

/*
 * Reset only after the caller has established transport
 * quiescence and discarded stale transaction data.
 */
Modbus_Result_t Modbus_Client_Reset(
    Modbus_Client_t *client);

#ifdef __cplusplus
}
#endif

#endif