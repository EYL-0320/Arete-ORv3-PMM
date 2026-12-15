#ifndef ARETE_MODBUS_FUNCTION_H
#define ARETE_MODBUS_FUNCTION_H

#include "modbus_rtu.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint8_t address;
    uint8_t function;

    uint16_t start_register;
    uint16_t quantity;
    uint16_t single_value;

    const uint8_t *register_data;
    size_t register_data_length;

    bool is_broadcast;

} Modbus_RegisterRequest_t;

/*
 * Supported generic request functions:
 * 0x03, 0x06 and 0x10.
 *
 * The frame must already have passed RTU decoding.
 * No register access or hardware operation is performed.
 *
 * On failure request is unchanged.
 * Register data is a non-owning view of the frame.
 * The input frame must remain valid and unchanged.
 */
Modbus_Result_t Modbus_Function_ParseRequest(
    const Modbus_RTU_FrameView_t *frame,
    Modbus_RegisterRequest_t *request);

/*
 * Read one register value from a parsed write request.
 * Supports 0x06 and 0x10.
 * Failure leaves value unchanged.
 */
Modbus_Result_t Modbus_Function_GetWriteValue(
    const Modbus_RegisterRequest_t *request,
    size_t index,
    uint16_t *value);

#ifdef __cplusplus
}
#endif

#endif