#include "uart_transport_hw.h"
#include "uart_transport_config.h"
#include "bsp_uart_io.h"
#include "bsp_uart_event.h"
#include "bsp_uart_quiescence.h"

static bool UART_Transport_HW_MapPort(
    UART_Transport_Port_t port,
    BSP_UART_Port_t *bsp_port)
{
    if (bsp_port == NULL)
    {
        return false;
    }

    switch (port)
    {
        case UART_TRANSPORT_PORT_UPSTREAM_RS485:
            *bsp_port = BSP_UART_UPSTREAM_RS485;
            return true;

        case UART_TRANSPORT_PORT_DOWNSTREAM_RS485:
            *bsp_port = BSP_UART_DOWNSTREAM_RS485;
            return true;

        case UART_TRANSPORT_PORT_DAISY_CHAIN:
            *bsp_port = BSP_UART_DAISY_CHAIN;
            return true;

        default:
            return false;
    }
}

static UART_Transport_Result_t UART_Transport_HW_MapResult(
    HAL_StatusTypeDef result)
{
    switch (result)
    {
        case HAL_OK:
            return UART_TRANSPORT_OK;

        case HAL_BUSY:
            return UART_TRANSPORT_BUSY;

        case HAL_TIMEOUT:
            return UART_TRANSPORT_TIMEOUT;

        case HAL_ERROR:
        default:
            return UART_TRANSPORT_HARDWARE_ERROR;
    }
}

UART_Transport_ErrorFlags_t UART_Transport_HW_MapError(
    uint32_t error)
{
    UART_Transport_ErrorFlags_t result =
        UART_TRANSPORT_ERROR_NONE;

    const uint32_t known =
        HAL_UART_ERROR_PE |
        HAL_UART_ERROR_FE |
        HAL_UART_ERROR_NE |
        HAL_UART_ERROR_ORE |
        HAL_UART_ERROR_DMA;

    if ((error & HAL_UART_ERROR_PE) != 0U)
    {
        result |= UART_TRANSPORT_ERROR_PARITY;
    }

    if ((error & HAL_UART_ERROR_FE) != 0U)
    {
        result |= UART_TRANSPORT_ERROR_FRAMING;
    }

    if ((error & HAL_UART_ERROR_NE) != 0U)
    {
        result |= UART_TRANSPORT_ERROR_NOISE;
    }

    if ((error & HAL_UART_ERROR_ORE) != 0U)
    {
        result |= UART_TRANSPORT_ERROR_OVERRUN;
    }

    if ((error & HAL_UART_ERROR_DMA) != 0U)
    {
        result |= UART_TRANSPORT_ERROR_DMA;
    }

    if ((error & ~known) != 0U)
    {
        result |= UART_TRANSPORT_ERROR_UNKNOWN_HW;
    }

    return result;
}

static UART_Transport_Result_t resolve_port(
    UART_Transport_Port_t port,
    BSP_UART_Port_t *bsp_port)
{
    if (!UART_Transport_HW_MapPort(port, bsp_port))
    {
        return UART_TRANSPORT_INVALID_PORT;
    }

    if (!BSP_UART_IsAvailable(*bsp_port))
    {
        return UART_TRANSPORT_NOT_AVAILABLE;
    }

    return UART_TRANSPORT_OK;
}

bool UART_Transport_HW_IsAvailable(
    UART_Transport_Port_t port)
{
    BSP_UART_Port_t bsp_port;

    return resolve_port(port, &bsp_port) ==
           UART_TRANSPORT_OK;
}

UART_Transport_Result_t UART_Transport_HW_StartRx(
    UART_Transport_Port_t port,
    uint8_t *buffer,
    size_t length)
{
    BSP_UART_Port_t bsp_port;
    UART_Transport_PortConfig_t config;

    UART_Transport_Result_t result =
        resolve_port(port, &bsp_port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    if (!UART_Transport_ConfigGet(port, &config))
    {
        return UART_TRANSPORT_INTERNAL_ERROR;
    }

    if ((buffer == NULL) ||
        (length == 0U) ||
        (length > config.rx_staging_size))
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    if ((config.rx_mode == UART_TRANSPORT_MODE_DMA) &&
        (((uintptr_t)buffer %
          UART_TRANSPORT_DMA_ALIGNMENT) != 0U))
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    return UART_Transport_HW_MapResult(
        BSP_UART_IO_StartRx(
            bsp_port, buffer, length));
}

UART_Transport_Result_t UART_Transport_HW_StartTx(
    UART_Transport_Port_t port,
    const uint8_t *buffer,
    size_t length)
{
    BSP_UART_Port_t bsp_port;
    UART_Transport_PortConfig_t config;

    UART_Transport_Result_t result =
        resolve_port(port, &bsp_port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    if (!UART_Transport_ConfigGet(port, &config))
    {
        return UART_TRANSPORT_INTERNAL_ERROR;
    }

    if ((buffer == NULL) ||
        (length == 0U) ||
        (length > config.max_tx_frame_size) ||
        (length > config.tx_staging_size))
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    if ((config.tx_mode == UART_TRANSPORT_MODE_DMA) &&
        (((uintptr_t)buffer %
          UART_TRANSPORT_DMA_ALIGNMENT) != 0U))
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    return UART_Transport_HW_MapResult(
        BSP_UART_IO_StartTx(
            bsp_port, buffer, length));
}

UART_Transport_Result_t UART_Transport_HW_AbortRx(
    UART_Transport_Port_t port)
{
    BSP_UART_Port_t bsp_port;

    UART_Transport_Result_t result =
        resolve_port(port, &bsp_port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    return UART_Transport_HW_MapResult(
        BSP_UART_IO_AbortRx(bsp_port));
}

UART_Transport_Result_t UART_Transport_HW_AbortTx(
    UART_Transport_Port_t port)
{
    BSP_UART_Port_t bsp_port;

    UART_Transport_Result_t result =
        resolve_port(port, &bsp_port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    return UART_Transport_HW_MapResult(
        BSP_UART_IO_AbortTx(bsp_port));
}

UART_Transport_Result_t UART_Transport_HW_GetState(
    UART_Transport_Port_t port,
    UART_Transport_HW_State_t *state)
{
    BSP_UART_Port_t bsp_port;
    HAL_UART_StateTypeDef hal_state;

    UART_Transport_Result_t result =
        resolve_port(port, &bsp_port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    if (state == NULL)
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    result = UART_Transport_HW_MapResult(
        BSP_UART_IO_GetState(
            bsp_port, &hal_state));

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    UART_Transport_HW_State_t snapshot = {false, false};

    switch (hal_state)
    {
        case HAL_UART_STATE_READY:
            snapshot.rx_ready = true;
            snapshot.tx_ready = true;
            break;

        case HAL_UART_STATE_BUSY_TX:
            snapshot.rx_ready = true;
            break;

        case HAL_UART_STATE_BUSY_RX:
            snapshot.tx_ready = true;
            break;

        default:
            break;
    }

    *state = snapshot;

    return UART_TRANSPORT_OK;
}

UART_Transport_Result_t UART_Transport_HW_GetError(
    UART_Transport_Port_t port,
    UART_Transport_ErrorFlags_t *errors)
{
    BSP_UART_Port_t bsp_port;
    uint32_t hal_error;

    UART_Transport_Result_t result =
        resolve_port(port, &bsp_port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    if (errors == NULL)
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    result = UART_Transport_HW_MapResult(
        BSP_UART_IO_GetError(
            bsp_port, &hal_error));

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    *errors = UART_Transport_HW_MapError(hal_error);

    return UART_TRANSPORT_OK;
}

bool UART_Transport_HW_PopEvent(
    UART_Transport_Port_t port,
    UART_Transport_Event_t *event)
{
    BSP_UART_Port_t bsp_port;

    if ((event == NULL) ||
        !UART_Transport_HW_MapPort(port, &bsp_port))
    {
        return false;
    }

    return BSP_UART_Event_Pop(bsp_port, event);
}

bool UART_Transport_HW_GetEventStatus(
    UART_Transport_Port_t port,
    UART_Transport_HW_EventStatus_t *status)
{
    BSP_UART_Port_t bsp_port;
    BSP_UART_EventStatus_t snapshot;

    if ((status == NULL) ||
        !UART_Transport_HW_MapPort(port, &bsp_port))
    {
        return false;
    }

    if (!BSP_UART_Event_GetStatus(
            bsp_port, &snapshot))
    {
        return false;
    }

    status->pending = snapshot.pending;
    status->dropped = snapshot.dropped;
    status->overflow = snapshot.overflow;

    return true;
}


bool UART_Transport_HW_GetQuiescence(
    UART_Transport_Port_t port,
    UART_Transport_HW_Quiescence_t *snapshot)
{
    BSP_UART_Port_t bsp_port;
    BSP_UART_Quiescence_t hardware;

    if (snapshot == NULL)
    {
        return false;
    }

    if (!UART_Transport_HW_MapPort(port, &bsp_port))
    {
        return false;
    }

    if (!BSP_UART_Quiescence_Get(bsp_port, &hardware))
    {
        return false;
    }

    const UART_Transport_HW_Quiescence_t result =
    {
        .rx_quiet = hardware.rx_quiet,
        .tx_quiet = hardware.tx_quiet,
        .tx_wire_idle = hardware.tx_wire_idle
    };

    *snapshot = result;

    return true;
}

uint32_t UART_Transport_HW_GetTimeUs(void)
{
    return BSP_UART_Quiescence_GetTimeUs();
}

bool UART_Transport_HW_ResetEvents(
    UART_Transport_Port_t port)
{
    BSP_UART_Port_t bsp_port;

    if (!UART_Transport_HW_MapPort(port, &bsp_port))
    {
        return false;
    }

    return BSP_UART_Event_Reset(bsp_port);
}


bool UART_Transport_HW_CheckIrqIdle(
    UART_Transport_Port_t port)
{
    BSP_UART_Port_t bsp_port;

    switch (port)
    {
        case UART_TRANSPORT_PORT_UPSTREAM_RS485:
            bsp_port = BSP_UART_UPSTREAM_RS485;
            break;

        case UART_TRANSPORT_PORT_DOWNSTREAM_RS485:
            bsp_port = BSP_UART_DOWNSTREAM_RS485;
            break;

        case UART_TRANSPORT_PORT_DAISY_CHAIN:
            bsp_port = BSP_UART_DAISY_CHAIN;
            break;

        default:
            return false;
    }

    return BSP_UART_Quiescence_CheckIrqIdle(bsp_port);
}

bool UART_Transport_HW_CheckRecoveryBarrier(
    UART_Transport_Port_t port)
{
    UART_Transport_HW_Quiescence_t quiet;
    UART_Transport_HW_EventStatus_t events;

    if (__get_IPSR() != 0U)
    {
        return false;
    }

    const uint32_t previous = __get_PRIMASK();

    __disable_irq();
    __DMB();

    const bool eligible =
        UART_Transport_HW_GetQuiescence(port, &quiet) &&
        quiet.rx_quiet &&
        quiet.tx_quiet &&
        quiet.tx_wire_idle &&
        UART_Transport_HW_CheckIrqIdle(port) &&
        UART_Transport_HW_GetEventStatus(port, &events) &&
        !events.overflow &&
        (events.pending == 0U) &&
        UART_Transport_HW_CheckIrqIdle(port);

    __DMB();
    __set_PRIMASK(previous);

    return eligible;
}


/*
 * Read-only eligibility snapshot.
 *
 * Interrupt masking protects software observations,
 * but cannot stop autonomous peripheral activity.
 * No HAL start or abort is called while IRQs are masked.
 */
static bool check_direction_barrier(
    UART_Transport_Port_t port,
    bool receive)
{
    UART_Transport_PortConfig_t config;
    UART_Transport_HW_Quiescence_t quiet;
    UART_Transport_HW_EventStatus_t events;

    if ((__get_IPSR() != 0U) ||
        !UART_Transport_ConfigGet(port, &config))
    {
        return false;
    }

    const uint32_t previous = __get_PRIMASK();

    __disable_irq();
    __DMB();

    bool eligible = false;

    if (UART_Transport_HW_GetQuiescence(port, &quiet) &&
        UART_Transport_HW_CheckIrqIdle(port) &&
        UART_Transport_HW_GetEventStatus(port, &events) &&
        !events.overflow &&
        (events.pending == 0U))
    {
        if (config.rs485)
        {
            eligible =
                quiet.rx_quiet &&
                quiet.tx_quiet &&
                quiet.tx_wire_idle;
        }
        else if (receive)
        {
            /*
             * Daisy RX must not depend on TX completion.
             */
            eligible = quiet.rx_quiet;
        }
        else
        {
            /*
             * USART BUSY can reflect ongoing reception.
             * For independent TX, check TC directly.
             */
            BSP_UART_Port_t bsp_port;

            if (UART_Transport_HW_MapPort(port, &bsp_port))
            {
                UART_HandleTypeDef *uart =
                    BSP_UART_GetHandle(bsp_port);

                if ((uart != NULL) &&
                    (uart->Instance != NULL))
                {
                    eligible =
                        quiet.tx_quiet &&
                        ((uart->Instance->ISR &
                          USART_ISR_TC) != 0U);
                }
            }
        }
    }

    eligible =
        eligible &&
        UART_Transport_HW_CheckIrqIdle(port);

    __DMB();
    __set_PRIMASK(previous);

    return eligible;
}

bool UART_Transport_HW_CheckRxBarrier(
    UART_Transport_Port_t port)
{
    return check_direction_barrier(port, true);
}

bool UART_Transport_HW_CheckTxBarrier(
    UART_Transport_Port_t port)
{
    return check_direction_barrier(port, false);
}
