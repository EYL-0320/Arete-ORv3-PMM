#include "uart_transport_timeout.h"

#include <stdint.h>

bool UART_Transport_Timeout_GetTxUs(
    UART_Transport_Port_t port,
    size_t length,
    uint32_t *timeout_us)
{
    UART_Transport_PortConfig_t config;

    if ((timeout_us == NULL) ||
        (length == 0U) ||
        !UART_Transport_ConfigGet(port, &config))
    {
        return false;
    }

    if ((config.baud_rate == 0U) ||
        (length > config.max_tx_frame_size) ||
        (length > config.tx_staging_size) ||
        (length > UINT16_MAX))
    {
        return false;
    }

    uint64_t bits_per_byte =
        UINT64_C(1) +
        (uint64_t)config.data_bits +
        (uint64_t)config.stop_bits;

    if (config.parity != UART_TRANSPORT_PARITY_NONE)
    {
        bits_per_byte++;
    }

    const uint64_t numerator =
        (uint64_t)length *
        bits_per_byte *
        UINT64_C(1000000);

    uint64_t duration =
        (numerator + (uint64_t)config.baud_rate - UINT64_C(1)) /
        (uint64_t)config.baud_rate;

    duration += UART_TRANSPORT_TX_MARGIN_US;

    if (duration < UART_TRANSPORT_TX_MIN_TIMEOUT_US)
    {
        duration = UART_TRANSPORT_TX_MIN_TIMEOUT_US;
    }

    if (duration > INT32_MAX)
    {
        return false;
    }

    *timeout_us = (uint32_t)duration;

    return true;
}

bool UART_Transport_Deadline_Start(
    UART_Transport_Deadline_t *deadline,
    uint32_t now_us,
    uint32_t duration_us)
{
    if ((deadline == NULL) ||
        (duration_us == 0U) ||
        (duration_us > (uint32_t)INT32_MAX))
    {
        return false;
    }

    deadline->start_us = now_us;
    deadline->duration_us = duration_us;
    deadline->active = true;

    return true;
}

void UART_Transport_Deadline_Stop(
    UART_Transport_Deadline_t *deadline)
{
    if (deadline != NULL)
    {
        deadline->active = false;
    }
}

bool UART_Transport_Deadline_IsExpired(
    const UART_Transport_Deadline_t *deadline,
    uint32_t now_us)
{
    if ((deadline == NULL) ||
        !deadline->active)
    {
        return false;
    }

    return (uint32_t)(now_us - deadline->start_us) >=
           deadline->duration_us;
}
