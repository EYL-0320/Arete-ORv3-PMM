#include "modbus_rtu.h"
#include "modbus_crc16.h"

#include <string.h>

_Static_assert(
    MODBUS_RTU_MAX_ADU_SIZE ==
    MODBUS_RTU_ADDRESS_SIZE +
    MODBUS_PDU_MAX_SIZE +
    MODBUS_RTU_CRC_SIZE,
    "Invalid RTU maximum size");

_Static_assert(
    MODBUS_RTU_MAX_DATA_SIZE + 1U ==
    MODBUS_PDU_MAX_SIZE,
    "Invalid PDU maximum size");

static Modbus_Result_t validate_fields(
    uint8_t address,
    uint8_t function,
    size_t data_length)
{
    if (address > MODBUS_ADDRESS_MAX)
    {
        return MODBUS_INVALID_ADDRESS;
    }

    /*
     * Function zero is invalid.
     * 0x80 cannot represent an exception to function zero.
     */
    if ((function == 0U) ||
        (function == MODBUS_EXCEPTION_MASK))
    {
        return MODBUS_INVALID_FUNCTION;
    }

    if (data_length > MODBUS_RTU_MAX_DATA_SIZE)
    {
        return MODBUS_INVALID_LENGTH;
    }

    if ((function & MODBUS_EXCEPTION_MASK) != 0U)
    {
        /*
         * Exception responses contain exactly one
         * exception-code byte and cannot be broadcast.
         */
        if (address == MODBUS_ADDRESS_BROADCAST)
        {
            return MODBUS_INVALID_ADDRESS;
        }

        if (data_length != 1U)
        {
            return MODBUS_INVALID_LENGTH;
        }
    }

    return MODBUS_OK;
}

Modbus_Result_t Modbus_RTU_Encode(
    uint8_t address,
    uint8_t function,
    const uint8_t *data,
    size_t data_length,
    uint8_t *output,
    size_t capacity,
    size_t *written)
{
    if ((output == NULL) ||
        (written == NULL) ||
        ((data == NULL) && (data_length != 0U)))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    const Modbus_Result_t result = validate_fields(
        address,
        function,
        data_length);

    if (result != MODBUS_OK)
    {
        return result;
    }

    const size_t required =
        MODBUS_RTU_MIN_ADU_SIZE + data_length;

    if (capacity < required)
    {
        return MODBUS_NO_SPACE;
    }

    output[0] = address;
    output[1] = function;

    if (data_length != 0U)
    {
        memcpy(&output[2], data, data_length);
    }

    uint16_t crc = 0U;

    /*
     * Arguments are valid by construction.
     * The CRC operation cannot fail on this path.
     */
    (void)Modbus_CRC16_Calculate(
        output,
        required - MODBUS_RTU_CRC_SIZE,
        &crc);

    output[required - 2U] =
        (uint8_t)(crc & UINT16_C(0x00FF));

    output[required - 1U] =
        (uint8_t)(crc >> 8U);

    *written = required;

    return MODBUS_OK;
}

Modbus_Result_t Modbus_RTU_Decode(
    const uint8_t *frame,
    size_t length,
    Modbus_RTU_FrameView_t *view)
{
    if ((frame == NULL) || (view == NULL))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if ((length < MODBUS_RTU_MIN_ADU_SIZE) ||
        (length > MODBUS_RTU_MAX_ADU_SIZE))
    {
        return MODBUS_INVALID_LENGTH;
    }

    if (!Modbus_CRC16_Verify(frame, length))
    {
        return MODBUS_INVALID_CRC;
    }

    const size_t data_length =
        length - MODBUS_RTU_MIN_ADU_SIZE;

    const Modbus_Result_t result = validate_fields(
        frame[0],
        frame[1],
        data_length);

    if (result != MODBUS_OK)
    {
        return result;
    }

    const Modbus_RTU_FrameView_t decoded =
    {
        .address = frame[0],
        .function = frame[1],
        .data = &frame[2],
        .data_length = data_length,
        .is_broadcast =
            frame[0] == MODBUS_ADDRESS_BROADCAST,
        .is_exception =
            (frame[1] & MODBUS_EXCEPTION_MASK) != 0U
    };

    *view = decoded;

    return MODBUS_OK;
}