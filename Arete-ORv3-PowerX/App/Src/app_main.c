#include "app_main.h"
#include "app_config.h"
#include "bsp_board.h"
#include "device_manager.h"
#include "uart_transport.h"

#include <stdbool.h>
#include "stm32h5xx_hal.h"

static uint32_t last_process_tick = 0U;

/*
 * Transport is initialized without starting UART RX/TX.
 * Explicit port activation belongs to a later driver.
 */
static bool uart_transport_ready = false;

void App_Init(void)
{
    uart_transport_ready =
        (UART_Transport_Init() == UART_TRANSPORT_OK);

    Device_Manager_Init();

    last_process_tick = HAL_GetTick();
}

void App_Process(void)
{
    /* Service asynchronous BSP events on every loop. */
    BSP_Board_Process();

    /*
     * Main-context, bounded transport processing.
     * No automatic port start, transmit or recovery.
     */
    if (uart_transport_ready)
    {
        UART_Transport_Process();
    }

    uint32_t current_tick = HAL_GetTick();

    Device_Manager_Process(current_tick);

    if ((uint32_t)(current_tick - last_process_tick)
        >= APP_PROCESS_INTERVAL_MS)
    {
        last_process_tick = current_tick;

        /*
         * Future periodic application processing.
         */
    }
}