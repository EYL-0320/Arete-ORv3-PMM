
#include "bsp_board.h"
#include "bsp_uart.h"

bool BSP_Board_Init(void)
{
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
