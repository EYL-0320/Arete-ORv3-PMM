
#ifndef BSP_CONFIG_H
#define BSP_CONFIG_H

/*
 * Temporary board configuration.
 * Update after the official schematic is available.
 */

#define BSP_BOARD_NAME              "Arete-ORv3-PMM"
#define BSP_BOARD_MCU               "STM32H563ZIT6"

/* Logical UART availability */
#define BSP_UART_UPSTREAM_ENABLED    1U
#define BSP_UART_DOWNSTREAM_ENABLED  1U
#define BSP_UART_DAISY_ENABLED       0U

/* CubeMX-generated UART handles */
#define BSP_UART_UPSTREAM_HANDLE     huart1
#define BSP_UART_DOWNSTREAM_HANDLE   huart3
#define BSP_UART_DAISY_HANDLE        huart2

#endif /* BSP_CONFIG_H */
