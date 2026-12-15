#ifndef ARETE_MODBUS_SERVER_H
#define ARETE_MODBUS_SERVER_H

#include "modbus_function.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Stateless protocol core.
 * No register access, hardware operation or UART TX.
 *
 * All buffers and output objects must not overlap.
 */
Modbus_Result_t Modbus_Server_ParseRequest(
    uint8_t local_address,
    const uint8_t *frame,
    size_t length,
    Modbus_RegisterRequest_t *request);

/*
 * Build a response only after application-level authorization
 * and successful register operation.
 *
 * FC03: values must contain exactly quantity register values.
 * FC06/FC10: values must be NULL and value_count must be zero.
 * Broadcast requests never produce responses.
 */
Modbus_Result_t Modbus_Server_BuildResponse(
    const Modbus_RegisterRequest_t *request,
    const uint16_t *values,
    size_t value_count,
    uint8_t *output,
    size_t capacity,
    size_t *written);

/*
 * Only use after a CRC-valid request addressed to this server.
 * No response to broadcast.
 */
Modbus_Result_t Modbus_Server_BuildException(
    uint8_t address,
    uint8_t function,
    Modbus_Exception_t exception,
    uint8_t *output,
    size_t capacity,
    size_t *written);

#ifdef __cplusplus
}
#endif

#endif