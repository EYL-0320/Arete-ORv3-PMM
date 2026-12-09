
#include "bsp_uart.h"
#include "bsp_config.h"

#include <stddef.h>

#if BSP_UART_UPSTREAM_ENABLED
extern UART_HandleTypeDef BSP_UART_UPSTREAM_HANDLE;
#endif

#if BSP_UART_DOWNSTREAM_ENABLED
extern UART_HandleTypeDef BSP_UART_DOWNSTREAM_HANDLE;
#endif

#if BSP_UART_DAISY_ENABLED
extern UART_HandleTypeDef BSP_UART_DAISY_HANDLE;
#endif

static UART_HandleTypeDef *const uart_map[BSP_UART_PORT_COUNT] =
{
#if BSP_UART_UPSTREAM_ENABLED
    [BSP_UART_UPSTREAM_RS485] =
        &BSP_UART_UPSTREAM_HANDLE,
#else
    [BSP_UART_UPSTREAM_RS485] = NULL,
#endif

#if BSP_UART_DOWNSTREAM_ENABLED
    [BSP_UART_DOWNSTREAM_RS485] =
        &BSP_UART_DOWNSTREAM_HANDLE,
#else
    [BSP_UART_DOWNSTREAM_RS485] = NULL,
#endif

#if BSP_UART_DAISY_ENABLED
    [BSP_UART_DAISY_CHAIN] =
        &BSP_UART_DAISY_HANDLE,
#else
    [BSP_UART_DAISY_CHAIN] = NULL,
#endif
};

bool BSP_UART_Init(void)
{
    /* Validate required logical ports. */
    if (!BSP_UART_IsAvailable(BSP_UART_UPSTREAM_RS485))
    {
        return false;
    }

    if (!BSP_UART_IsAvailable(BSP_UART_DOWNSTREAM_RS485))
    {
        return false;
    }

#if BSP_UART_DAISY_ENABLED
    if (!BSP_UART_IsAvailable(BSP_UART_DAISY_CHAIN))
    {
        return false;
    }
#endif

    /* Prevent duplicate peripheral mappings. */
    for (uint32_t i = 0U; i < BSP_UART_PORT_COUNT; i++)
    {
        if (uart_map[i] == NULL)
        {
            continue;
        }

        for (uint32_t j = i + 1U;
             j < BSP_UART_PORT_COUNT;
             j++)
        {
            if (uart_map[j] == NULL)
            {
                continue;
            }

            if ((uart_map[i] == uart_map[j]) ||
                (uart_map[i]->Instance ==
                 uart_map[j]->Instance))
            {
                return false;
            }
        }
    }

    return true;
}

UART_HandleTypeDef *BSP_UART_GetHandle(
    BSP_UART_Port_t port)
{
    if ((uint32_t)port >= BSP_UART_PORT_COUNT)
    {
        return NULL;
    }

    return uart_map[port];
}

bool BSP_UART_IsAvailable(BSP_UART_Port_t port)
{
    UART_HandleTypeDef *handle =
        BSP_UART_GetHandle(port);

    if (handle == NULL)
    {
        return false;
    }

    if ((handle->Instance == NULL) ||
        (handle->Init.BaudRate == 0U))
    {
        return false;
    }

    if (HAL_UART_GetState(handle) ==
        HAL_UART_STATE_RESET)
    {
        return false;
    }

    return true;
}

BSP_UART_Port_t BSP_UART_GetPort(
    const UART_HandleTypeDef *handle)
{
    if (handle == NULL)
    {
        return BSP_UART_PORT_COUNT;
    }

    for (uint32_t i = 0U;
         i < BSP_UART_PORT_COUNT;
         i++)
    {
        if (uart_map[i] == handle)
        {
            return (BSP_UART_Port_t)i;
        }
    }

    return BSP_UART_PORT_COUNT;
}

uint32_t BSP_UART_GetBaudRate(
    BSP_UART_Port_t port)
{
    UART_HandleTypeDef *handle =
        BSP_UART_GetHandle(port);

    if (handle == NULL)
    {
        return 0U;
    }

    return handle->Init.BaudRate;
}
