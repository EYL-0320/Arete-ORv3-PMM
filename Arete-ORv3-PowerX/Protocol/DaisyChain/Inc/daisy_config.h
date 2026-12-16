#ifndef DAISY_CONFIG_H
#define DAISY_CONFIG_H

/*
 * Product reference:
 * Arete Rev 1.7, sections 4.4 and 4.6.
 *
 * UART baud is the current firmware configuration.
 * No wire framing or allocation table is defined here.
 */

#define DAISY_UART_BAUD_RATE             (9600U)

#define DAISY_SHELF_ID_PSU               (0U)
#define DAISY_SHELF_ID_BBU               (1U)
#define DAISY_SHELF_ID_MAX               (7U)

#define DAISY_WIRE_PROTOCOL_APPROVED     (0U)
#define DAISY_AUTOMATIC_TX_ENABLED       (0U)

#if DAISY_WIRE_PROTOCOL_APPROVED != 0U
#error "Wire protocol requires a separately approved specification"
#endif

#if DAISY_AUTOMATIC_TX_ENABLED != 0U
#error "Automatic Daisy Chain TX is not authorized"
#endif

#endif
