#include "app_main.h"
#include "app_config.h"
#include "stm32h5xx_hal.h"

static uint32_t last_process_tick = 0U;

void App_Init(void)
{
    last_process_tick = HAL_GetTick();
}

void App_Process(void)
{
    uint32_t current_tick = HAL_GetTick();

    if ((uint32_t)(current_tick - last_process_tick)
        >= APP_PROCESS_INTERVAL_MS)
    {
        last_process_tick = current_tick;

        /*
         * Future periodic application processing.
         */
    }
}