#include "bsp_timer.h"
#include "bsp_config.h"
#include "stm32h5xx_hal.h"

/* CubeMX-generated timer handle */
extern TIM_HandleTypeDef BSP_TIMER_HANDLE;

static bool timer_initialized = false;

bool BSP_Timer_Init(void)
{
    TIM_HandleTypeDef *const timer = &BSP_TIMER_HANDLE;

    if (timer_initialized)
    {
        return true;
    }

    /* Verify timer instance */
    if (timer->Instance != BSP_TIMER_INSTANCE)
    {
        return false;
    }

    /* Verify HAL initialization state */
    if (HAL_TIM_Base_GetState(timer) != HAL_TIM_STATE_READY)
    {
        return false;
    }

    /* Verify timer prescaler configuration */
    if (timer->Init.Prescaler !=
        ((BSP_TIMER_CLOCK_HZ / BSP_TIMER_FREQUENCY_HZ) - 1U))
    {
        return false;
    }

    /* Verify counter period */
    if (timer->Init.Period != BSP_TIMER_PERIOD)
    {
        return false;
    }

    /* Verify counter mode */
    if (timer->Init.CounterMode != TIM_COUNTERMODE_UP)
    {
        return false;
    }

    /* Reset counter before starting */
    __HAL_TIM_SET_COUNTER(timer, 0U);

    /* Clear pending update flag */
    __HAL_TIM_CLEAR_FLAG(timer, TIM_FLAG_UPDATE);

    /* Start free-running timer without interrupt */
    if (HAL_TIM_Base_Start(timer) != HAL_OK)
    {
        return false;
    }

    timer_initialized = true;

    return true;
}

uint32_t BSP_Timer_GetUs(void)
{
    return __HAL_TIM_GET_COUNTER(&BSP_TIMER_HANDLE);
}

uint32_t BSP_Timer_GetElapsedUs(uint32_t start_us)
{
    return BSP_Timer_GetUs() - start_us;
}

bool BSP_Timer_IsExpired(uint32_t start_us,
                         uint32_t timeout_us)
{
    return BSP_Timer_GetElapsedUs(start_us) >= timeout_us;
}