#include "bsp_board.h"
#include "bsp_uart.h"
#include "bsp_timer.h"
#include "bsp_i2c.h"
#include "bsp_gpio.h"
#include "bsp_adc.h"
#include "bsp_flash.h"

static volatile BSP_Board_InitError_t board_init_error =
    BSP_BOARD_INIT_ERROR_NOT_RUN;

bool BSP_Board_Init(void)
{
    board_init_error = BSP_BOARD_INIT_ERROR_NOT_RUN;
    if (!BSP_Timer_Init())
    {
        board_init_error = BSP_BOARD_INIT_ERROR_TIMER;
        return false;
    }

    if (!BSP_UART_Init())
    {
        board_init_error = BSP_BOARD_INIT_ERROR_UART;
        return false;
    }

    if (!BSP_I2C_Init())
    {
        board_init_error = BSP_BOARD_INIT_ERROR_I2C;
        return false;
    }

    if (!BSP_GPIO_Init())
    {
        board_init_error = BSP_BOARD_INIT_ERROR_GPIO;
        return false;
    }

    if (!BSP_ADC_Init())
    {
        board_init_error = BSP_BOARD_INIT_ERROR_ADC;
        return false;
    }

    if (!BSP_Flash_Init())
    {
        board_init_error = BSP_BOARD_INIT_ERROR_FLASH;
        return false;
    }

    board_init_error = BSP_BOARD_INIT_ERROR_NONE;

    return true;
}

/*
 * Main-context processing for asynchronous BSP modules.
 */
void BSP_Board_Process(void)
{
    BSP_ADC_Process();
}

/*
 * Return the last recorded board initialization result.
 */
BSP_Board_InitError_t BSP_Board_GetInitError(void)
{
    return board_init_error;
}
