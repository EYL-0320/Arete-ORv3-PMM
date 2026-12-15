#ifndef UART_TRANSPORT_CONFIG_H
#define UART_TRANSPORT_CONFIG_H

#include "uart_transport_types.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Logical UART configuration.
 *
 * This header does not configure STM32 peripherals.
 * CubeMX and BSP remain responsible for hardware setup.
 */

#define UART_TRANSPORT_DMA_ALIGNMENT          16U
#define UART_TRANSPORT_TX_FRAME_QUEUE_DEPTH   16U

/* Upstream RS485 - USART1 */

#define UART_TRANSPORT_UPSTREAM_BAUD_RATE        115200U
#define UART_TRANSPORT_UPSTREAM_RX_RING_SIZE     1024U
#define UART_TRANSPORT_UPSTREAM_TX_RING_SIZE     1024U
#define UART_TRANSPORT_UPSTREAM_RX_STAGING_SIZE  256U
#define UART_TRANSPORT_UPSTREAM_TX_STAGING_SIZE  256U

/* Downstream RS485 - USART3 */

#define UART_TRANSPORT_DOWNSTREAM_BAUD_RATE        115200U
#define UART_TRANSPORT_DOWNSTREAM_RX_RING_SIZE     1024U
#define UART_TRANSPORT_DOWNSTREAM_TX_RING_SIZE     1024U
#define UART_TRANSPORT_DOWNSTREAM_RX_STAGING_SIZE  256U
#define UART_TRANSPORT_DOWNSTREAM_TX_STAGING_SIZE  256U

/* Daisy Chain - USART2 */

#define UART_TRANSPORT_DAISY_BAUD_RATE        9600U
#define UART_TRANSPORT_DAISY_RX_RING_SIZE     512U
#define UART_TRANSPORT_DAISY_TX_RING_SIZE     512U
#define UART_TRANSPORT_DAISY_RX_STAGING_SIZE  128U
#define UART_TRANSPORT_DAISY_TX_STAGING_SIZE  128U

#define UART_TRANSPORT_TOTAL_PAYLOAD_BYTES ( \
    UART_TRANSPORT_UPSTREAM_RX_RING_SIZE + \
    UART_TRANSPORT_UPSTREAM_TX_RING_SIZE + \
    UART_TRANSPORT_UPSTREAM_RX_STAGING_SIZE + \
    UART_TRANSPORT_UPSTREAM_TX_STAGING_SIZE + \
    UART_TRANSPORT_DOWNSTREAM_RX_RING_SIZE + \
    UART_TRANSPORT_DOWNSTREAM_TX_RING_SIZE + \
    UART_TRANSPORT_DOWNSTREAM_RX_STAGING_SIZE + \
    UART_TRANSPORT_DOWNSTREAM_TX_STAGING_SIZE + \
    UART_TRANSPORT_DAISY_RX_RING_SIZE + \
    UART_TRANSPORT_DAISY_TX_RING_SIZE + \
    UART_TRANSPORT_DAISY_RX_STAGING_SIZE + \
    UART_TRANSPORT_DAISY_TX_STAGING_SIZE \
)

typedef enum
{
    UART_TRANSPORT_PARITY_NONE = 0,
    UART_TRANSPORT_PARITY_EVEN
} UART_Transport_Parity_t;

typedef struct
{
    uint32_t baud_rate;

    uint8_t data_bits;
    uint8_t stop_bits;

    UART_Transport_Parity_t parity;

    UART_Transport_Mode_t rx_mode;
    UART_Transport_Mode_t tx_mode;

    bool rs485;

    size_t rx_ring_size;
    size_t tx_ring_size;
    size_t rx_staging_size;
    size_t tx_staging_size;

    size_t max_tx_frame_size;
    size_t tx_frame_queue_depth;

} UART_Transport_PortConfig_t;

/*
 * Return the logical configuration of a valid port.
 *
 * Returns false for invalid port or NULL output.
 * An invalid request does not modify the output.
 *
 * Data bits describe payload bits, not HAL word length.
 * The actual DMA alignment and cache requirements must
 * be verified before the hardware integration phase.
 */
static inline bool UART_Transport_ConfigGet(
    UART_Transport_Port_t port,
    UART_Transport_PortConfig_t *out)
{
    static const UART_Transport_PortConfig_t configs[] =
    {
        {
            UART_TRANSPORT_UPSTREAM_BAUD_RATE,
            8U,
            1U,
            UART_TRANSPORT_PARITY_NONE,
            UART_TRANSPORT_MODE_DMA,
            UART_TRANSPORT_MODE_DMA,
            true,
            UART_TRANSPORT_UPSTREAM_RX_RING_SIZE,
            UART_TRANSPORT_UPSTREAM_TX_RING_SIZE,
            UART_TRANSPORT_UPSTREAM_RX_STAGING_SIZE,
            UART_TRANSPORT_UPSTREAM_TX_STAGING_SIZE,
            UART_TRANSPORT_UPSTREAM_TX_STAGING_SIZE,
            UART_TRANSPORT_TX_FRAME_QUEUE_DEPTH
        },
        {
            UART_TRANSPORT_DOWNSTREAM_BAUD_RATE,
            8U,
            1U,
            UART_TRANSPORT_PARITY_EVEN,
            UART_TRANSPORT_MODE_DMA,
            UART_TRANSPORT_MODE_DMA,
            true,
            UART_TRANSPORT_DOWNSTREAM_RX_RING_SIZE,
            UART_TRANSPORT_DOWNSTREAM_TX_RING_SIZE,
            UART_TRANSPORT_DOWNSTREAM_RX_STAGING_SIZE,
            UART_TRANSPORT_DOWNSTREAM_TX_STAGING_SIZE,
            UART_TRANSPORT_DOWNSTREAM_TX_STAGING_SIZE,
            UART_TRANSPORT_TX_FRAME_QUEUE_DEPTH
        },
        {
            UART_TRANSPORT_DAISY_BAUD_RATE,
            8U,
            1U,
            UART_TRANSPORT_PARITY_NONE,
            UART_TRANSPORT_MODE_INTERRUPT,
            UART_TRANSPORT_MODE_INTERRUPT,
            false,
            UART_TRANSPORT_DAISY_RX_RING_SIZE,
            UART_TRANSPORT_DAISY_TX_RING_SIZE,
            UART_TRANSPORT_DAISY_RX_STAGING_SIZE,
            UART_TRANSPORT_DAISY_TX_STAGING_SIZE,
            UART_TRANSPORT_DAISY_TX_STAGING_SIZE,
            UART_TRANSPORT_TX_FRAME_QUEUE_DEPTH
        }
    };

    if ((out == NULL) ||
        ((unsigned int)port >=
         (sizeof(configs) / sizeof(configs[0]))))
    {
        return false;
    }

    *out = configs[(unsigned int)port];

    return true;
}

#endif /* UART_TRANSPORT_CONFIG_H */
