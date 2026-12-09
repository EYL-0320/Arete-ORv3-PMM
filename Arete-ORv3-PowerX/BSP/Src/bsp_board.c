
#include "bsp_board.h"
#include "bsp_uart.h"
#include "bsp_timer.h"

bool BSP_Board_Init(void)
{
    if (!BSP_Timer_Init())
    {
        return false;
    }

    if (!BSP_UART_Init())
    {
        return false;
    }

    /*
     * Future BSP modules:
     *
     * BSP_GPIO_Init();
     * BSP_I2C_Init();
     * BSP_ADC_Init();
     * BSP_Flash_Init();
     */

    return true;
}
