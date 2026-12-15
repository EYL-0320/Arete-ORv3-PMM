#ifndef ARETE_MODBUS_EXCEPTION_H
#define ARETE_MODBUS_EXCEPTION_H

#include "modbus_server.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Build a protocol exception for a complete request.
 * Caller must establish a valid RTU timing boundary.
 *
 * Invalid CRC, foreign address, broadcast, exception
 * frames and successful requests produce no response.
 *
 * No register operation or UART transmission.
 */
Modbus_Result_t Modbus_Exception_FromRequest(
    uint8_t local_address,
    const uint8_t *frame,
    size_t length,
    uint8_t *output,
    size_t capacity,
    size_t *written);

#ifdef __cplusplus
}
#endif

#endif