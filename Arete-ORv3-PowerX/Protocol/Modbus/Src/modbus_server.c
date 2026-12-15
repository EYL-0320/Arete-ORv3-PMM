#include "modbus_server.h"

static void write_be16(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)(value >> 8U);
    data[1] = (uint8_t)value;
}

static bool valid_exception(Modbus_Exception_t exception)
{
    switch (exception)
    {
        case MODBUS_EXCEPTION_ILLEGAL_FUNCTION:
        case MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS:
        case MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE:
        case MODBUS_EXCEPTION_SERVER_FAILURE:
        case MODBUS_EXCEPTION_ACKNOWLEDGE:
        case MODBUS_EXCEPTION_SERVER_BUSY:
        case MODBUS_EXCEPTION_MEMORY_PARITY:
        case MODBUS_EXCEPTION_GATEWAY_PATH:
        case MODBUS_EXCEPTION_GATEWAY_TARGET:
            return true;

        default:
            return false;
    }
}

Modbus_Result_t Modbus_Server_ParseRequest(
    uint8_t local_address,
    const uint8_t *frame,
    size_t length,
    Modbus_RegisterRequest_t *request)
{
    if ((frame == NULL) || (request == NULL))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if ((local_address < MODBUS_ADDRESS_MIN) ||
        (local_address > MODBUS_ADDRESS_MAX))
    {
        return MODBUS_INVALID_ADDRESS;
    }

    Modbus_RTU_FrameView_t view;

    const Modbus_Result_t result =
        Modbus_RTU_Decode(frame, length, &view);

    if (result != MODBUS_OK)
    {
        return result;
    }

    if ((!view.is_broadcast) &&
        (view.address != local_address))
    {
        return MODBUS_NO_DATA;
    }

    return Modbus_Function_ParseRequest(&view, request);
}

Modbus_Result_t Modbus_Server_BuildResponse(
    const Modbus_RegisterRequest_t *request,
    const uint16_t *values,
    size_t value_count,
    uint8_t *output,
    size_t capacity,
    size_t *written)
{
    if ((request == NULL) ||
        (output == NULL) ||
        (written == NULL))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (request->is_broadcast !=
        (request->address == MODBUS_ADDRESS_BROADCAST))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (request->is_broadcast)
    {
        *written = 0U;
        return MODBUS_NO_DATA;
    }

    if (request->address > MODBUS_ADDRESS_MAX)
    {
        return MODBUS_INVALID_ADDRESS;
    }

    if ((request->quantity == 0U) ||
        (((uint32_t)request->start_register +
          (uint32_t)request->quantity) > UINT32_C(65536)))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    uint8_t payload[MODBUS_RTU_MAX_DATA_SIZE];
    size_t length = 4U;

    switch (request->function)
    {
        case MODBUS_FC_READ_HOLDING_REGISTERS:

            if ((values == NULL) ||
                (request->quantity > MODBUS_MAX_READ_REGISTERS) ||
                (value_count != (size_t)request->quantity))
            {
                return MODBUS_INVALID_ARGUMENT;
            }

            payload[0] = (uint8_t)(value_count * 2U);

            for (size_t i = 0U; i < value_count; ++i)
            {
                write_be16(
                    &payload[1U + i * 2U],
                    values[i]);
            }

            length = 1U + value_count * 2U;
            break;

        case MODBUS_FC_WRITE_SINGLE_REGISTER:

            if ((request->quantity != 1U) ||
                (values != NULL) ||
                (value_count != 0U))
            {
                return MODBUS_INVALID_ARGUMENT;
            }

            write_be16(payload, request->start_register);
            write_be16(&payload[2], request->single_value);
            break;

        case MODBUS_FC_WRITE_MULTIPLE_REGISTERS:

            if ((request->quantity > MODBUS_MAX_WRITE_REGISTERS) ||
                (values != NULL) ||
                (value_count != 0U))
            {
                return MODBUS_INVALID_ARGUMENT;
            }

            write_be16(payload, request->start_register);
            write_be16(&payload[2], request->quantity);
            break;

        default:
            return MODBUS_UNSUPPORTED;
    }

    return Modbus_RTU_Encode(
        request->address,
        request->function,
        payload,
        length,
        output,
        capacity,
        written);
}

Modbus_Result_t Modbus_Server_BuildException(
    uint8_t address,
    uint8_t function,
    Modbus_Exception_t exception,
    uint8_t *output,
    size_t capacity,
    size_t *written)
{
    if ((output == NULL) || (written == NULL))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (address == MODBUS_ADDRESS_BROADCAST)
    {
        *written = 0U;
        return MODBUS_NO_DATA;
    }

    if ((function == 0U) ||
        ((function & MODBUS_EXCEPTION_MASK) != 0U))
    {
        return MODBUS_INVALID_FUNCTION;
    }

    if (!valid_exception(exception))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    const uint8_t data = (uint8_t)exception;

    return Modbus_RTU_Encode(
        address,
        (uint8_t)(function | MODBUS_EXCEPTION_MASK),
        &data,
        1U,
        output,
        capacity,
        written);
}