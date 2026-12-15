#ifndef ARETE_BSP_UART_QUIESCENCE_H
#define ARETE_BSP_UART_QUIESCENCE_H

#include "bsp_uart.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Diagnostic hardware snapshot.
 *
 * A true result alone does not authorize buffer reuse.
 * The transport must also resolve its operation state,
 * terminal events and pending interrupt/event ownership.
 */
typedef struct
{
    bool rx_quiet;
    bool tx_quiet;
    bool tx_wire_idle;
} BSP_UART_Quiescence_t;

/*
 * Main-context only.
 * Does not start, abort or reset any peripheral.
 * Output remains unchanged on invalid arguments.
 */
bool BSP_UART_Quiescence_Get(
    BSP_UART_Port_t port,
    BSP_UART_Quiescence_t *snapshot);

/*
 * Requires successful BSP_Timer_Init().
 */
uint32_t BSP_UART_Quiescence_GetTimeUs(void);

/*
 * Main-context diagnostic snapshot.
 * Checks dedicated UART/DMA NVIC pending and active bits.
 *
 * Does not clear IRQs or reset event queues.
 * A true result alone does not authorize buffer reuse.
 */
bool BSP_UART_Quiescence_CheckIrqIdle(
    BSP_UART_Port_t port);

#ifdef __cplusplus
}
#endif

#endif
