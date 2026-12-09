
#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32h5xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    BSP_UART_UPSTREAM_RS485 = 0,
    BSP_UART_DOWNSTREAM_RS485,
    BSP_UART_DAISY_CHAIN,

    BSP_UART_PORT_COUNT

} BSP_UART_Port_t;

bool BSP_UART_Init(void);

bool BSP_UART_IsAvailable(BSP_UART_Port_t port);

UART_HandleTypeDef *BSP_UART_GetHandle(
    BSP_UART_Port_t port);

BSP_UART_Port_t BSP_UART_GetPort(
    const UART_HandleTypeDef *handle);

uint32_t BSP_UART_GetBaudRate(
    BSP_UART_Port_t port);

#ifdef __cplusplus
}
#endif

#endif /* BSP_UART_H */
