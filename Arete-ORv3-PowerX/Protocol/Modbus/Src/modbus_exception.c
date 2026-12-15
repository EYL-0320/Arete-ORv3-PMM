#include "modbus_exception.h"

static bool request_range_invalid(
    const Modbus_RTU_FrameView_t *view)
{
    uint16_t start;
    uint16_t quantity;

    if ((view == NULL) || (view->data == NULL))
    {
        return false;
    }

    if (view->function == MODBUS_FC_READ_HOLDING_REGISTERS)
    {
        if (view->data_length != 4U)
        {
            return false;
        }
    }
    else if (view->function ==
             MODBUS_FC_WRITE_MULTIPLE_REGISTERS)
    {
        if (view->data_length < 5U)
        {
            return false;
        }
    }
    else
    {
        return false;
    }

    start = (uint16_t)(
        ((uint16_t)view->data[0] << 8U) |
        (uint16_t)view->data[1]);

    quantity = (uint16_t)(
        ((uint16_t)view->data[2] << 8U) |
        (uint16_t)view->data[3]);

    if (quantity == 0U)
    {
        return false;
    }

    if (view->function == MODBUS_FC_READ_HOLDING_REGISTERS)
    {
        if (quantity > MODBUS_MAX_READ_REGISTERS)
        {
            return false;
        }
    }
    else
    {
        const size_t bytes = (size_t)quantity * 2U;

        if ((quantity > MODBUS_MAX_WRITE_REGISTERS) ||
            ((size_t)view->data[4] != bytes) ||
            (view->data_length != (5U + bytes)))
        {
            return false;
        }
    }

    return (((uint32_t)start + (uint32_t)quantity) >
            UINT32_C(65536));
}

Modbus_Result_t Modbus_Exception_FromRequest(
    uint8_t local_address,
    const uint8_t *frame,
    size_t length,
    uint8_t *output,
    size_t capacity,
    size_t *written)
{
    Modbus_RTU_FrameView_t view;
    Modbus_RegisterRequest_t request;
    Modbus_Result_t result;
    Modbus_Exception_t exception;

    if ((frame == NULL) || (output == NULL) ||
        (written == NULL) ||
        (local_address < MODBUS_ADDRESS_MIN) ||
        (local_address > MODBUS_ADDRESS_MAX))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    *written = 0U;

    result = Modbus_RTU_Decode(frame, length, &view);

    if (result != MODBUS_OK)
    {
        return result;
    }

    if ((view.address != local_address) ||
        view.is_broadcast || view.is_exception)
    {
        return MODBUS_NO_DATA;
    }

    result = Modbus_Server_ParseRequest(
        local_address, frame, length, &request);

    if (result == MODBUS_OK)
    {
        return MODBUS_NO_DATA;
    }

    if ((result == MODBUS_UNSUPPORTED) ||
        (result == MODBUS_INVALID_FUNCTION))
    {
        exception = MODBUS_EXCEPTION_ILLEGAL_FUNCTION;
    }
    else if ((result == MODBUS_INVALID_LENGTH) ||
             (result == MODBUS_INVALID_ARGUMENT))
    {
        exception = request_range_invalid(&view) ?
            MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS :
            MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }
    else
    {
        return result;
    }

    return Modbus_Server_BuildException(
        local_address,
        view.function,
        exception,
        output,
        capacity,
        written);
}