#ifndef ARETE_MODBUS_RTU_H
#define ARETE_MODBUS_RTU_H

#include "modbus_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Non-owning decoded frame view.
 * The input frame must remain valid and unchanged
 * while the view is used.
 */
typedef struct
{
    uint8_t address;
    uint8_t function;
    const uint8_t *data;
    size_t data_length;
    bool is_broadcast;
    bool is_exception;

} Modbus_RTU_FrameView_t;

/*
 * Encode one complete RTU ADU.
 *
 * The caller owns all buffers.
 * Input data, output storage and written must not overlap.
 * NULL data is valid only for zero-length payloads.
 *
 * Invalid arguments leave output and written unchanged.
 *
 * This codec validates generic frame structure only.
 * Function-specific semantics belong to higher layers.
 */
Modbus_Result_t Modbus_RTU_Encode(
    uint8_t address,
    uint8_t function,
    const uint8_t *data,
    size_t data_length,
    uint8_t *output,
    size_t capacity,
    size_t *written);

/*
 * Decode a complete frame whose boundary was already
 * established by the caller.
 *
 * This function does not detect serial timing boundaries.
 * Frame storage and output view must not overlap.
 * Failure leaves the output view unchanged.
 */
Modbus_Result_t Modbus_RTU_Decode(
    const uint8_t *frame,
    size_t length,
    Modbus_RTU_FrameView_t *view);

#ifdef __cplusplus
}
#endif

#endif