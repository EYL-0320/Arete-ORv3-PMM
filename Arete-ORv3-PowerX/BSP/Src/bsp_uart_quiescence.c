#include "bsp_uart_quiescence.h"
#include "bsp_timer.h"

#include <stddef.h>

static bool valid_port(BSP_UART_Port_t port)
{
    return (port == BSP_UART_UPSTREAM_RS485) ||
           (port == BSP_UART_DOWNSTREAM_RS485) ||
           (port == BSP_UART_DAISY_CHAIN);
}

static bool dma_port(BSP_UART_Port_t port)
{
    return (port == BSP_UART_UPSTREAM_RS485) ||
           (port == BSP_UART_DOWNSTREAM_RS485);
}

/*
 * Fail closed when DMA state or hardware enable
 * does not prove an inactive channel.
 */
static bool dma_quiet(const DMA_HandleTypeDef *dma)
{
    if ((dma == NULL) || (dma->Instance == NULL))
    {
        return false;
    }

    return (dma->Mode == DMA_NORMAL) &&
           (dma->State == HAL_DMA_STATE_READY) &&
           ((dma->Instance->CCR & DMA_CCR_EN) == 0U);
}

bool BSP_UART_Quiescence_Get(
    BSP_UART_Port_t port,
    BSP_UART_Quiescence_t *snapshot)
{
    if ((snapshot == NULL) ||
        !valid_port(port) ||
        !BSP_UART_IsAvailable(port))
    {
        return false;
    }

    UART_HandleTypeDef *uart = BSP_UART_GetHandle(port);

    if ((uart == NULL) || (uart->Instance == NULL))
    {
        return false;
    }

    BSP_UART_Quiescence_t result = {false, false, false};

    /*
     * Take a short coherent software/register snapshot.
     * No blocking HAL operation is performed here.
     */
    const uint32_t previous = __get_PRIMASK();

    __disable_irq();
    __DMB();

    const uint32_t cr1 = uart->Instance->CR1;
    const uint32_t cr3 = uart->Instance->CR3;
    const uint32_t isr = uart->Instance->ISR;

    const uint32_t rx_cr1_mask =
        USART_CR1_PEIE |
        USART_CR1_IDLEIE |
        USART_CR1_RXNEIE_RXFNEIE;

    const uint32_t rx_cr3_mask =
        USART_CR3_DMAR |
        USART_CR3_EIE |
        USART_CR3_RXFTIE;

    const uint32_t tx_cr1_mask =
        USART_CR1_TCIE |
        USART_CR1_TXEIE_TXFNFIE;

    const uint32_t tx_cr3_mask =
        USART_CR3_DMAT |
        USART_CR3_TXFTIE;

    result.rx_quiet =
        (uart->RxState == HAL_UART_STATE_READY) &&
        ((cr1 & rx_cr1_mask) == 0U) &&
        ((cr3 & rx_cr3_mask) == 0U);

    result.tx_quiet =
        (uart->gState == HAL_UART_STATE_READY) &&
        ((cr1 & tx_cr1_mask) == 0U) &&
        ((cr3 & tx_cr3_mask) == 0U);

    if (dma_port(port))
    {
        result.rx_quiet =
            result.rx_quiet &&
            dma_quiet(uart->hdmarx);

        result.tx_quiet =
            result.tx_quiet &&
            dma_quiet(uart->hdmatx);
    }

    result.tx_wire_idle =
        ((isr & USART_ISR_TC) != 0U) &&
        ((isr & USART_ISR_BUSY) == 0U);

    __DMB();
    __set_PRIMASK(previous);

    *snapshot = result;

    return true;
}

uint32_t BSP_UART_Quiescence_GetTimeUs(void)
{
    return BSP_Timer_GetUs();
}


/*
 * The caller must mask interrupts before taking this
 * diagnostic snapshot.
 */
static bool irq_is_idle(IRQn_Type irq)
{
    return (NVIC_GetPendingIRQ(irq) == 0U) &&
           (NVIC_GetActive(irq) == 0U);
}

bool BSP_UART_Quiescence_CheckIrqIdle(
    BSP_UART_Port_t port)
{
    if (__get_IPSR() != 0U)
    {
        return false;
    }

    if (!BSP_UART_IsAvailable(port))
    {
        return false;
    }

    const uint32_t previous = __get_PRIMASK();

    __disable_irq();
    __DMB();

    bool idle = false;

    switch (port)
    {
        case BSP_UART_UPSTREAM_RS485:
            idle =
                irq_is_idle(USART1_IRQn) &&
                irq_is_idle(GPDMA1_Channel0_IRQn) &&
                irq_is_idle(GPDMA1_Channel1_IRQn);
            break;

        case BSP_UART_DOWNSTREAM_RS485:
            idle =
                irq_is_idle(USART3_IRQn) &&
                irq_is_idle(GPDMA1_Channel2_IRQn) &&
                irq_is_idle(GPDMA1_Channel3_IRQn);
            break;

        case BSP_UART_DAISY_CHAIN:
            idle = irq_is_idle(USART2_IRQn);
            break;

        default:
            break;
    }

    __DMB();
    __set_PRIMASK(previous);

    return idle;
}
