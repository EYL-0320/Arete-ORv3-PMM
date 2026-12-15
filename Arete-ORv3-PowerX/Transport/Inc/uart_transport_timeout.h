#ifndef ARETE_UART_TRANSPORT_TIMEOUT_H
#define ARETE_UART_TRANSPORT_TIMEOUT_H

#include "uart_transport_config.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UART_TRANSPORT_ABORT_TIMEOUT_US     UINT32_C(100000)
#define UART_TRANSPORT_TX_MARGIN_US         UINT32_C(20000)
#define UART_TRANSPORT_TX_MIN_TIMEOUT_US    UINT32_C(20000)

/*
 * Main-context deadline tracking.
 * A zero-initialized deadline is inactive.
 */
typedef struct
{
    uint32_t start_us;
    uint32_t duration_us;
    bool active;
} UART_Transport_Deadline_t;

/*
 * Calculate a TX deadline from baud rate, frame format
 * and payload length. Output remains unchanged on failure.
 */
bool UART_Transport_Timeout_GetTxUs(
    UART_Transport_Port_t port,
    size_t length,
    uint32_t *timeout_us);

/*
 * Start a deadline using a caller-supplied timer value.
 * Invalid arguments leave the deadline unchanged.
 */
bool UART_Transport_Deadline_Start(
    UART_Transport_Deadline_t *deadline,
    uint32_t now_us,
    uint32_t duration_us);

void UART_Transport_Deadline_Stop(
    UART_Transport_Deadline_t *deadline);

/*
 * Unsigned subtraction supports a single timer wrap.
 * The caller must service deadlines regularly.
 */
bool UART_Transport_Deadline_IsExpired(
    const UART_Transport_Deadline_t *deadline,
    uint32_t now_us);

#ifdef __cplusplus
}
#endif

#endif
