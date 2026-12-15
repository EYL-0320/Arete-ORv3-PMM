#include "bsp_uart_event.h"
#include "bsp_timer.h"

#include <stddef.h>
#include <stdint.h>

#define BSP_UART_EVENT_PORTS 3U

#if (USE_HAL_UART_REGISTER_CALLBACKS != 0U)
#error "Static UART callback ownership required"
#endif

static UART_Transport_EventQueue_t
    queues[BSP_UART_EVENT_PORTS];

static bool port_index(
    BSP_UART_Port_t port,
    size_t *index)
{
    if (index == NULL)
    {
        return false;
    }

    switch (port)
    {
        case BSP_UART_UPSTREAM_RS485:
            *index = 0U;
            return true;

        case BSP_UART_DOWNSTREAM_RS485:
            *index = 1U;
            return true;

        case BSP_UART_DAISY_CHAIN:
            *index = 2U;
            return true;

        default:
            return false;
    }
}

static bool handle_index(
    UART_HandleTypeDef *handle,
    size_t *index)
{
    if ((handle == NULL) || (index == NULL))
    {
        return false;
    }

    if (handle ==
        BSP_UART_GetHandle(BSP_UART_UPSTREAM_RS485))
    {
        *index = 0U;
        return true;
    }

    if (handle ==
        BSP_UART_GetHandle(BSP_UART_DOWNSTREAM_RS485))
    {
        *index = 1U;
        return true;
    }

    if (handle ==
        BSP_UART_GetHandle(BSP_UART_DAISY_CHAIN))
    {
        *index = 2U;
        return true;
    }

    return false;
}

static uint32_t enter_critical(void)
{
    uint32_t previous = __get_PRIMASK();

    __disable_irq();
    __DMB();

    return previous;
}

static void leave_critical(uint32_t previous)
{
    __DMB();
    __set_PRIMASK(previous);
}

static void publish(
    UART_HandleTypeDef *handle,
    UART_Transport_EventType_t type,
    uint16_t size,
    uint32_t error)
{
    size_t index;

    if (!handle_index(handle, &index))
    {
        return;
    }

    uint32_t previous = enter_critical();

    /*
     * Capture the timestamp inside the same critical
     * section used to publish the event.
     * BSP timer initialization must precede UART use.
     */
    const UART_Transport_Event_t event =
    {
        .type = type,
        .rx_size = size,
        .raw_error = error,
        .timestamp_us = BSP_Timer_GetUs()
    };

    /*
     * Push records overflow and dropped events.
     * Only a bounded timer register read is added.
     */
    (void)UART_Transport_EventQueue_Push(
        &queues[index], &event);

    leave_critical(previous);
}

bool BSP_UART_Event_Pop(
    BSP_UART_Port_t port,
    UART_Transport_Event_t *event)
{
    size_t index;

    if ((event == NULL) ||
        !port_index(port, &index))
    {
        return false;
    }

    uint32_t previous = enter_critical();

    bool result = UART_Transport_EventQueue_Pop(
        &queues[index], event);

    leave_critical(previous);

    return result;
}

bool BSP_UART_Event_GetStatus(
    BSP_UART_Port_t port,
    BSP_UART_EventStatus_t *status)
{
    size_t index;

    if ((status == NULL) ||
        !port_index(port, &index))
    {
        return false;
    }

    uint32_t previous = enter_critical();

    status->pending =
        UART_Transport_EventQueue_GetCount(
            &queues[index]);

    status->dropped =
        UART_Transport_EventQueue_GetDropped(
            &queues[index]);

    status->overflow =
        UART_Transport_EventQueue_HasOverflow(
            &queues[index]);

    leave_critical(previous);

    return true;
}

bool BSP_UART_Event_Reset(
    BSP_UART_Port_t port)
{
    size_t index;

    if (!port_index(port, &index))
    {
        return false;
    }

    /*
     * Caller must establish hardware quiescence.
     * This function does not abort UART or DMA.
     */

    uint32_t previous = enter_critical();

    UART_Transport_EventQueue_Reset(
        &queues[index]);

    leave_critical(previous);

    return true;
}

void HAL_UARTEx_RxEventCallback(
    UART_HandleTypeDef *huart,
    uint16_t Size)
{
    if (huart == NULL)
    {
        return;
    }

    UART_Transport_EventType_t type;

    switch (HAL_UARTEx_GetRxEventType(huart))
    {
        case HAL_UART_RXEVENT_IDLE:
            type = UART_TRANSPORT_EVENT_RX_IDLE;
            break;

        case HAL_UART_RXEVENT_TC:
            type = UART_TRANSPORT_EVENT_RX_TC;
            break;

        case HAL_UART_RXEVENT_HT:
            type = UART_TRANSPORT_EVENT_RX_HT;
            break;

        default:
            type = UART_TRANSPORT_EVENT_RX_UNKNOWN;
            break;
    }

    publish(huart, type, Size, 0U);
}

void HAL_UART_TxCpltCallback(
    UART_HandleTypeDef *huart)
{
    publish(
        huart,
        UART_TRANSPORT_EVENT_TX_COMPLETE,
        0U, 0U);
}

void HAL_UART_ErrorCallback(
    UART_HandleTypeDef *huart)
{
    if (huart == NULL)
    {
        return;
    }

    const uint32_t error =
        HAL_UART_GetError(huart);

    publish(
        huart,
        UART_TRANSPORT_EVENT_ERROR,
        0U, error);
}

void HAL_UART_AbortReceiveCpltCallback(
    UART_HandleTypeDef *huart)
{
    publish(
        huart,
        UART_TRANSPORT_EVENT_RX_ABORT_COMPLETE,
        0U, 0U);
}

void HAL_UART_AbortTransmitCpltCallback(
    UART_HandleTypeDef *huart)
{
    publish(
        huart,
        UART_TRANSPORT_EVENT_TX_ABORT_COMPLETE,
        0U, 0U);
}
