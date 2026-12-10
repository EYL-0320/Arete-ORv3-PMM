#include "bsp_board.h"
#include "bsp_uart.h"
#include "bsp_timer.h"
#include "bsp_i2c.h"
#include "bsp_gpio.h"
#include "bsp_adc.h"
#include "bsp_flash.h"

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

    if (!BSP_I2C_Init())
    {
        return false;
    }

    if (!BSP_GPIO_Init())
    {
        return false;
    }

    if (!BSP_ADC_Init())
    {
        return false;
    }

    if (!BSP_Flash_Init())
    {
        return false;
    }

    return true;
}
