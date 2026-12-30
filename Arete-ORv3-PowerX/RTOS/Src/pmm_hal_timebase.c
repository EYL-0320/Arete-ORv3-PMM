/*
 * Dedicated HAL timebase for PMM FreeRTOS build. TIM2 stays untouched;
 * SysTick belongs exclusively to FreeRTOS. This file is absent in bare-metal.
 */
#include "main.h"

#define PMM_HAL_TIMER_HZ 1000000U

HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
    /* The current IOC configures APB1 divider = 1.
     * Refuse an unreviewed clock tree rather than miscount HAL time. */
    if (((RCC->CFGR2 & RCC_CFGR2_PPRE1) != 0U) ||
        (TickPriority >= (1UL << __NVIC_PRIO_BITS)))
    {
        return HAL_ERROR;
    }

    const uint32_t pclk = HAL_RCC_GetPCLK1Freq();
    const uint32_t tick_ms = (uint32_t)uwTickFreq;
    if ((pclk < PMM_HAL_TIMER_HZ) || ((pclk % PMM_HAL_TIMER_HZ) != 0U) ||
        ((pclk / PMM_HAL_TIMER_HZ) > 65536U) ||
        (tick_ms == 0U) || (tick_ms > 65U))
    {
        return HAL_ERROR;
    }

    HAL_NVIC_DisableIRQ(TIM6_IRQn);
    __HAL_RCC_TIM6_CLK_ENABLE();

    TIM6->CR1 = 0U;
    TIM6->DIER = 0U;
    TIM6->PSC = (pclk / PMM_HAL_TIMER_HZ) - 1U;
    TIM6->ARR = (1000U * tick_ms) - 1U;
    TIM6->EGR = TIM_EGR_UG;
    TIM6->SR = 0U;
    TIM6->CNT = 0U;
    HAL_NVIC_ClearPendingIRQ(TIM6_IRQn);
    HAL_NVIC_SetPriority(TIM6_IRQn, TickPriority, 0U);
    uwTickPrio = TickPriority;
    TIM6->DIER = TIM_DIER_UIE;
    TIM6->CR1 = TIM_CR1_CEN;
    HAL_NVIC_EnableIRQ(TIM6_IRQn);
    return HAL_OK;
}

void TIM6_IRQHandler(void)
{
    if (((TIM6->SR & TIM_SR_UIF) != 0U) &&
        ((TIM6->DIER & TIM_DIER_UIE) != 0U))
    {
        TIM6->SR = 0U;
        HAL_IncTick();
    }
}

void HAL_SuspendTick(void)
{
    TIM6->DIER &= ~TIM_DIER_UIE;
}

void HAL_ResumeTick(void)
{
    TIM6->SR = 0U;
    HAL_NVIC_ClearPendingIRQ(TIM6_IRQn);
    TIM6->DIER |= TIM_DIER_UIE;
}
