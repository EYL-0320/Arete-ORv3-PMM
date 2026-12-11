#include "app_main.h"
#include "app_config.h"
#include "bsp_board.h"
#include "device_manager.h"
#include "stm32h5xx_hal.h"

static uint32_t last_process_tick = 0U;

void App_Init(void)
{
    Device_Manager_Init();

    last_process_tick = HAL_GetTick();
}

void App_Process(void)
{
    /* Service asynchronous BSP events on every loop. */
    BSP_Board_Process();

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