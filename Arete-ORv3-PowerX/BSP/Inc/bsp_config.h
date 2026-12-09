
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
#define BSP_UART_DAISY_ENABLED       1U

/* CubeMX-generated UART handles */
#define BSP_UART_UPSTREAM_HANDLE     huart1
#define BSP_UART_DOWNSTREAM_HANDLE   huart3
#define BSP_UART_DAISY_HANDLE        huart2

/* Timer Configuration */
#define BSP_TIMER_HANDLE          htim2
#define BSP_TIMER_INSTANCE        TIM2
#define BSP_TIMER_CLOCK_HZ        32000000U
#define BSP_TIMER_FREQUENCY_HZ    1000000U
#define BSP_TIMER_PERIOD          0xFFFFFFFFU

#endif /* BSP_CONFIG_H */
