
#ifndef BSP_BOARD_H
#define BSP_BOARD_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Board initialization result.
 * Records the first BSP module that failed.
 */
typedef enum
{
    BSP_BOARD_INIT_ERROR_NONE = 0,
    BSP_BOARD_INIT_ERROR_TIMER,
    BSP_BOARD_INIT_ERROR_UART,
    BSP_BOARD_INIT_ERROR_I2C,
    BSP_BOARD_INIT_ERROR_GPIO,
    BSP_BOARD_INIT_ERROR_ADC,
    BSP_BOARD_INIT_ERROR_FLASH,
    BSP_BOARD_INIT_ERROR_NOT_RUN

} BSP_Board_InitError_t;

bool BSP_Board_Init(void);

/*
 * Return the most recent board initialization result.
 * Call from the main application context.
 */
BSP_Board_InitError_t BSP_Board_GetInitError(void);

/*
 * Process BSP events from the main application context.
 * Call on every main loop iteration.
 */
void BSP_Board_Process(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_BOARD_H */
