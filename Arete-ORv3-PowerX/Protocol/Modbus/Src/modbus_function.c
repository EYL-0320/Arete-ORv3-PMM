#include "modbus_function.h"

static uint16_t read_be16(const uint8_t *data)
{
    return (uint16_t)(
        ((uint16_t)data[0] << 8U) |
        (uint16_t)data[1]);
}

static bool valid_range(
    uint16_t start,
    uint16_t quantity)
{
    return (quantity != 0U) &&
        (((uint32_t)start + (uint32_t)quantity) <=
         UINT32_C(65536));
}

Modbus_Result_t Modbus_Function_ParseRequest(
    const Modbus_RTU_FrameView_t *frame,
    Modbus_RegisterRequest_t *request)
{
    if ((frame == NULL) ||
        (request == NULL) ||
        ((frame->data == NULL) &&
         (frame->data_length != 0U)))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (frame->address > MODBUS_ADDRESS_MAX)
    {
        return MODBUS_INVALID_ADDRESS;
    }

    if (frame->is_broadcast !=
        (frame->address == MODBUS_ADDRESS_BROADCAST))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (frame->is_exception ||
        ((frame->function & MODBUS_EXCEPTION_MASK) != 0U) ||
        (frame->function == 0U))
    {
        return MODBUS_INVALID_FUNCTION;
    }

    if (frame->data_length > MODBUS_RTU_MAX_DATA_SIZE)
    {
        return MODBUS_INVALID_LENGTH;
    }

    Modbus_RegisterRequest_t parsed = {0};

    parsed.address = frame->address;
    parsed.function = frame->function;
    parsed.is_broadcast = frame->is_broadcast;

    switch (frame->function)
    {
        case MODBUS_FC_READ_HOLDING_REGISTERS:

            if (frame->is_broadcast)
            {
                return MODBUS_INVALID_ADDRESS;
            }

            if (frame->data_length != 4U)
            {
                return MODBUS_INVALID_LENGTH;
            }

            parsed.start_register = read_be16(frame->data);
            parsed.quantity = read_be16(&frame->data[2]);

            if (parsed.quantity > MODBUS_MAX_READ_REGISTERS)
            {
                return MODBUS_INVALID_ARGUMENT;
            }

            if (!valid_range(
                    parsed.start_register,
                    parsed.quantity))
            {
                return MODBUS_INVALID_ARGUMENT;
            }

            break;

        case MODBUS_FC_WRITE_SINGLE_REGISTER:

            if (frame->data_length != 4U)
            {
                return MODBUS_INVALID_LENGTH;
            }

            parsed.start_register = read_be16(frame->data);
            parsed.quantity = 1U;
            parsed.single_value = read_be16(&frame->data[2]);

            break;

        case MODBUS_FC_WRITE_MULTIPLE_REGISTERS:
        {
            if (frame->data_length < 5U)
            {
                return MODBUS_INVALID_LENGTH;
            }

            parsed.start_register = read_be16(frame->data);
            parsed.quantity = read_be16(&frame->data[2]);

            if ((parsed.quantity > MODBUS_MAX_WRITE_REGISTERS) ||
                !valid_range(
                    parsed.start_register,
                    parsed.quantity))
            {
                return MODBUS_INVALID_ARGUMENT;
            }

            const size_t expected_bytes =
                (size_t)parsed.quantity * 2U;

            if (((size_t)frame->data[4] != expected_bytes) ||
                (frame->data_length != 5U + expected_bytes))
            {
                return MODBUS_INVALID_LENGTH;
            }

            parsed.register_data = &frame->data[5];
            parsed.register_data_length = expected_bytes;

            break;
        }

        default:
            return MODBUS_UNSUPPORTED;
    }

    *request = parsed;
    return MODBUS_OK;
}

Modbus_Result_t Modbus_Function_GetWriteValue(
    const Modbus_RegisterRequest_t *request,
    size_t index,
    uint16_t *value)
{
    if ((request == NULL) || (value == NULL))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (request->function ==
        MODBUS_FC_WRITE_SINGLE_REGISTER)
    {
        if ((request->quantity != 1U) || (index != 0U))
        {
            return MODBUS_INVALID_ARGUMENT;
        }

        *value = request->single_value;
        return MODBUS_OK;
    }

    if (request->function ==
        MODBUS_FC_WRITE_MULTIPLE_REGISTERS)
    {
        if ((request->register_data == NULL) ||
            (request->quantity == 0U) ||
            (request->quantity > MODBUS_MAX_WRITE_REGISTERS) ||
            (index >= (size_t)request->quantity) ||
            (request->register_data_length !=
             (size_t)request->quantity * 2U))
        {
            return MODBUS_INVALID_ARGUMENT;
        }

        *value = read_be16(
            &request->register_data[index * 2U]);

        return MODBUS_OK;
    }

    return MODBUS_INVALID_FUNCTION;
}