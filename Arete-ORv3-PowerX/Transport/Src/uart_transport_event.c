#include "uart_transport_event.h"

#include <string.h>

static bool valid_queue(
    const UART_Transport_EventQueue_t *queue)
{
    return (queue != NULL) &&
           (queue->head <
            UART_TRANSPORT_EVENT_QUEUE_DEPTH) &&
           (queue->tail <
            UART_TRANSPORT_EVENT_QUEUE_DEPTH) &&
           (queue->count <=
            UART_TRANSPORT_EVENT_QUEUE_DEPTH);
}

static size_t advance(size_t index)
{
    index++;

    if (index >= UART_TRANSPORT_EVENT_QUEUE_DEPTH)
    {
        index = 0U;
    }

    return index;
}

static void record_drop(
    UART_Transport_EventQueue_t *queue)
{
    queue->overflow = true;

    if (queue->dropped < UINT32_MAX)
    {
        queue->dropped++;
    }
}

void UART_Transport_EventQueue_Reset(
    UART_Transport_EventQueue_t *queue)
{
    if (queue != NULL)
    {
        memset(queue, 0, sizeof(*queue));
    }
}

bool UART_Transport_EventQueue_Push(
    UART_Transport_EventQueue_t *queue,
    const UART_Transport_Event_t *event)
{
    if (!valid_queue(queue) || (event == NULL))
    {
        return false;
    }

    if ((unsigned int)event->type >=
        (unsigned int)UART_TRANSPORT_EVENT_TYPE_COUNT)
    {
        record_drop(queue);
        return false;
    }

    if (queue->overflow ||
        (queue->count >=
         UART_TRANSPORT_EVENT_QUEUE_DEPTH))
    {
        record_drop(queue);
        return false;
    }

    queue->entries[queue->head] = *event;

    queue->head = advance(queue->head);
    queue->count++;

    return true;
}

bool UART_Transport_EventQueue_Pop(
    UART_Transport_EventQueue_t *queue,
    UART_Transport_Event_t *event)
{
    if (!valid_queue(queue) ||
        (event == NULL) ||
        (queue->count == 0U) ||
        queue->overflow)
    {
        return false;
    }

    *event = queue->entries[queue->tail];

    queue->tail = advance(queue->tail);
    queue->count--;

    return true;
}

size_t UART_Transport_EventQueue_GetCount(
    const UART_Transport_EventQueue_t *queue)
{
    return valid_queue(queue) ?
           queue->count : 0U;
}

bool UART_Transport_EventQueue_HasOverflow(
    const UART_Transport_EventQueue_t *queue)
{
    return valid_queue(queue) &&
           queue->overflow;
}

uint32_t UART_Transport_EventQueue_GetDropped(
    const UART_Transport_EventQueue_t *queue)
{
    return valid_queue(queue) ?
           queue->dropped : 0U;
}
