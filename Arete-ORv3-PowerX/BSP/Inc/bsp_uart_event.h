#ifndef ARETE_BSP_UART_EVENT_H
#define ARETE_BSP_UART_EVENT_H

#include "bsp_uart.h"
#include "uart_transport_event.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    size_t pending;
    uint32_t dropped;
    bool overflow;
} BSP_UART_EventStatus_t;

/*
 * Main-context consumer APIs.
 *
 * HAL callbacks publish metadata only.
 * No RX/TX operation is started by this module.
 *
 * Pop fails closed if event loss is detected.
 * GetStatus provides a coherent diagnostic snapshot.
 *
 * Reset requires confirmed hardware quiescence.
 * It must never be used to discard live events.
 */

bool BSP_UART_Event_Pop(
    BSP_UART_Port_t port,
    UART_Transport_Event_t *event);

bool BSP_UART_Event_GetStatus(
    BSP_UART_Port_t port,
    BSP_UART_EventStatus_t *status);

bool BSP_UART_Event_Reset(
    BSP_UART_Port_t port);

#ifdef __cplusplus
}
#endif

#endif
