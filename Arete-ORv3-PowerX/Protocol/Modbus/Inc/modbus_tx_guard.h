#ifndef ARETE_MODBUS_TX_GUARD_H
#define ARETE_MODBUS_TX_GUARD_H

#include "uart_transport_tx_token.h"
#include "modbus_client.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    MODBUS_TX_GUARD_IDLE = 0,
    MODBUS_TX_GUARD_WAIT,
    MODBUS_TX_GUARD_COMPLETE,
    MODBUS_TX_GUARD_QUARANTINED

} Modbus_TxGuardState_t;

typedef struct
{
    Modbus_TxGuardState_t state;

    UART_Transport_TxToken_t token;
    uint32_t started_us;
    uint32_t timeout_us;

} Modbus_TxGuard_t;

/*
 * Caller-owned main-context state.
 * No UART operation is performed.
 */
void Modbus_TxGuard_Init(
    Modbus_TxGuard_t *guard);

/*
 * Arm before submission.
 * Caller must exclusively own the selected TX path.
 */
Modbus_Result_t Modbus_TxGuard_Begin(
    Modbus_TxGuard_t *guard,
    UART_Transport_TxToken_t token,
    uint32_t now_us,
    uint32_t timeout_us);

/*
 * Completion token and time must originate from
 * a trusted, corresponding transport operation.
 */
Modbus_Result_t Modbus_TxGuard_Complete(
    Modbus_TxGuard_t *guard,
    UART_Transport_TxToken_t token,
    uint32_t completed_us);

Modbus_Result_t Modbus_TxGuard_Process(
    Modbus_TxGuard_t *guard,
    uint32_t now_us);

void Modbus_TxGuard_Invalidate(
    Modbus_TxGuard_t *guard);

/*
 * Caller must independently establish transport
 * quiescence and stale-transaction isolation.
 */
Modbus_Result_t Modbus_TxGuard_Reset(
    Modbus_TxGuard_t *guard,
    bool quiescent,
    bool stale_data_isolated);

#ifdef __cplusplus
}
#endif

#endif