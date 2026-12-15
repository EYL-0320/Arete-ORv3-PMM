#ifndef BSP_UART_IO_H
#define BSP_UART_IO_H

#include "bsp_uart.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Main-context only.
 *
 * HAL_OK means the asynchronous operation was accepted,
 * not that transmission or reception has completed.
 *
 * Caller retains buffer ownership until terminal completion
 * or confirmed abort.
 *
 * This layer does not schedule, retry, or rearm operations.
 * The caller must serialize operations and manage callbacks.
 */

HAL_StatusTypeDef BSP_UART_IO_StartRx(
    BSP_UART_Port_t port,
    uint8_t *buffer,
    size_t length);

HAL_StatusTypeDef BSP_UART_IO_StartTx(
    BSP_UART_Port_t port,
    const uint8_t *buffer,
    size_t length);

/*
 * Abort requests are asynchronous.
 * HAL_OK does not release buffer ownership.
 * Completion callbacks may execute before the API returns.
 */

HAL_StatusTypeDef BSP_UART_IO_AbortRx(
    BSP_UART_Port_t port);

HAL_StatusTypeDef BSP_UART_IO_AbortTx(
    BSP_UART_Port_t port);

/*
 * Diagnostic snapshots only.
 * READY is not proof of DMA quiescence or UART TC.
 */

HAL_StatusTypeDef BSP_UART_IO_GetState(
    BSP_UART_Port_t port,
    HAL_UART_StateTypeDef *state);

HAL_StatusTypeDef BSP_UART_IO_GetError(
    BSP_UART_Port_t port,
    uint32_t *error);

#ifdef __cplusplus
}
#endif

#endif /* BSP_UART_IO_H */
