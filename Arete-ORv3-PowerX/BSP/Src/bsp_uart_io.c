#include "bsp_uart_io.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Phase 02B-08 Batch 01.
 *
 * Thin HAL dispatch layer.
 * No automatic UART operation.
 * No callback ownership or event consumption yet.
 */

static bool valid_length(size_t length)
{
    return (length > 0U) &&
           (length <= UINT16_MAX);
}

static bool dma_port(BSP_UART_Port_t port)
{
    return (port == BSP_UART_UPSTREAM_RS485) ||
           (port == BSP_UART_DOWNSTREAM_RS485);
}

static bool valid_port(BSP_UART_Port_t port)
{
    return (port == BSP_UART_UPSTREAM_RS485) ||
           (port == BSP_UART_DOWNSTREAM_RS485) ||
           (port == BSP_UART_DAISY_CHAIN);
}

static UART_HandleTypeDef *get_handle(
    BSP_UART_Port_t port)
{
    if (!valid_port(port))
    {
        return NULL;
    }

    if (!BSP_UART_IsAvailable(port))
    {
        return NULL;
    }

    return BSP_UART_GetHandle(port);
}

HAL_StatusTypeDef BSP_UART_IO_StartRx(
    BSP_UART_Port_t port,
    uint8_t *buffer,
    size_t length)
{
    if ((buffer == NULL) || !valid_length(length))
    {
        return HAL_ERROR;
    }

    UART_HandleTypeDef *handle = get_handle(port);

    if (handle == NULL)
    {
        return HAL_ERROR;
    }

    if (dma_port(port))
    {
        if ((handle->hdmarx == NULL) ||
            (handle->hdmarx->Mode != DMA_NORMAL))
        {
            return HAL_ERROR;
        }

        return HAL_UARTEx_ReceiveToIdle_DMA(
            handle,
            buffer,
            (uint16_t)length);
    }

    return HAL_UARTEx_ReceiveToIdle_IT(
        handle,
        buffer,
        (uint16_t)length);
}

HAL_StatusTypeDef BSP_UART_IO_StartTx(
    BSP_UART_Port_t port,
    const uint8_t *buffer,
    size_t length)
{
    if ((buffer == NULL) || !valid_length(length))
    {
        return HAL_ERROR;
    }

    UART_HandleTypeDef *handle = get_handle(port);

    if (handle == NULL)
    {
        return HAL_ERROR;
    }

    if (dma_port(port))
    {
        if ((handle->hdmatx == NULL) ||
            (handle->hdmatx->Mode != DMA_NORMAL))
        {
            return HAL_ERROR;
        }

        return HAL_UART_Transmit_DMA(
            handle,
            buffer,
            (uint16_t)length);
    }

    return HAL_UART_Transmit_IT(
        handle,
        buffer,
        (uint16_t)length);
}

HAL_StatusTypeDef BSP_UART_IO_AbortRx(
    BSP_UART_Port_t port)
{
    UART_HandleTypeDef *handle = get_handle(port);

    if (handle == NULL)
    {
        return HAL_ERROR;
    }

    return HAL_UART_AbortReceive_IT(handle);
}

HAL_StatusTypeDef BSP_UART_IO_AbortTx(
    BSP_UART_Port_t port)
{
    UART_HandleTypeDef *handle = get_handle(port);

    if (handle == NULL)
    {
        return HAL_ERROR;
    }

    return HAL_UART_AbortTransmit_IT(handle);
}

HAL_StatusTypeDef BSP_UART_IO_GetState(
    BSP_UART_Port_t port,
    HAL_UART_StateTypeDef *state)
{
    if (state == NULL)
    {
        return HAL_ERROR;
    }

    UART_HandleTypeDef *handle = get_handle(port);

    if (handle == NULL)
    {
        return HAL_ERROR;
    }

    *state = HAL_UART_GetState(handle);

    return HAL_OK;
}

HAL_StatusTypeDef BSP_UART_IO_GetError(
    BSP_UART_Port_t port,
    uint32_t *error)
{
    if (error == NULL)
    {
        return HAL_ERROR;
    }

    UART_HandleTypeDef *handle = get_handle(port);

    if (handle == NULL)
    {
        return HAL_ERROR;
    }

    *error = HAL_UART_GetError(handle);

    return HAL_OK;
}
