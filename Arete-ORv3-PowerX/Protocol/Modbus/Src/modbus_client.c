#include "modbus_client.h"

#include <string.h>

static void write_be16(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)(value >> 8U);
    data[1] = (uint8_t)value;
}

static uint16_t read_be16(const uint8_t *data)
{
    return (uint16_t)(
        ((uint16_t)data[0] << 8U) |
        (uint16_t)data[1]);
}

static bool active(const Modbus_Client_t *client)
{
    return
        (client->state == MODBUS_CLIENT_WAIT_TX_COMPLETE) ||
        (client->state == MODBUS_CLIENT_WAIT_RESPONSE);
}

static Modbus_Result_t fail(
    Modbus_Client_t *client,
    Modbus_Result_t result)
{
    client->state = MODBUS_CLIENT_FAILED;
    client->result = result;

    return result;
}

void Modbus_Client_Init(Modbus_Client_t *client)
{
    if (client != NULL)
    {
        memset(client, 0, sizeof(*client));
        client->state = MODBUS_CLIENT_IDLE;
        client->result = MODBUS_OK;
    }
}

Modbus_Result_t Modbus_Client_Begin(
    Modbus_Client_t *client,
    uint8_t address,
    uint8_t function,
    uint16_t start_register,
    uint16_t quantity,
    const uint16_t *values,
    uint32_t timeout_us,
    uint8_t *output,
    size_t capacity,
    size_t *written)
{
    if ((client == NULL) ||
        (output == NULL) ||
        (written == NULL) ||
        (timeout_us == 0U) ||
        (timeout_us > (uint32_t)INT32_MAX))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (client->state != MODBUS_CLIENT_IDLE)
    {
        return MODBUS_BUSY;
    }

    if ((address < MODBUS_ADDRESS_MIN) ||
        (address > MODBUS_ADDRESS_MAX))
    {
        return MODBUS_INVALID_ADDRESS;
    }

    if ((quantity == 0U) ||
        (((uint32_t)start_register + (uint32_t)quantity) >
         UINT32_C(65536)))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    uint8_t payload[MODBUS_RTU_MAX_DATA_SIZE];
    size_t length = 4U;
    uint16_t single_value = 0U;

    write_be16(payload, start_register);

    switch (function)
    {
        case MODBUS_FC_READ_HOLDING_REGISTERS:

            if ((quantity > MODBUS_MAX_READ_REGISTERS) ||
                (values != NULL))
            {
                return MODBUS_INVALID_ARGUMENT;
            }

            write_be16(&payload[2], quantity);
            break;

        case MODBUS_FC_WRITE_SINGLE_REGISTER:

            if ((quantity != 1U) || (values == NULL))
            {
                return MODBUS_INVALID_ARGUMENT;
            }

            single_value = values[0];
            write_be16(&payload[2], single_value);
            break;

        case MODBUS_FC_WRITE_MULTIPLE_REGISTERS:

            if ((quantity > MODBUS_MAX_WRITE_REGISTERS) ||
                (values == NULL))
            {
                return MODBUS_INVALID_ARGUMENT;
            }

            write_be16(&payload[2], quantity);

            payload[4] = (uint8_t)((size_t)quantity * 2U);

            for (size_t i = 0U; i < (size_t)quantity; ++i)
            {
                write_be16(
                    &payload[5U + i * 2U],
                    values[i]);
            }

            length = 5U + (size_t)quantity * 2U;
            break;

        default:
            return MODBUS_UNSUPPORTED;
    }

    const Modbus_Result_t result = Modbus_RTU_Encode(
        address,
        function,
        payload,
        length,
        output,
        capacity,
        written);

    if (result != MODBUS_OK)
    {
        return result;
    }

    client->address = address;
    client->function = function;
    client->start_register = start_register;
    client->quantity = quantity;
    client->single_value = single_value;
    client->timeout_us = timeout_us;
    client->exception_code = 0U;
    client->value_count = 0U;
    client->result = MODBUS_BUSY;
    client->state = MODBUS_CLIENT_WAIT_TX_COMPLETE;

    return MODBUS_OK;
}

Modbus_Result_t Modbus_Client_NotifyTxComplete(
    Modbus_Client_t *client,
    uint32_t now_us)
{
    if (client == NULL)
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (client->state != MODBUS_CLIENT_WAIT_TX_COMPLETE)
    {
        return MODBUS_INVALID_STATE;
    }

    client->started_us = now_us;
    client->state = MODBUS_CLIENT_WAIT_RESPONSE;

    return MODBUS_OK;
}

Modbus_Result_t Modbus_Client_Process(
    Modbus_Client_t *client,
    uint32_t now_us)
{
    if (client == NULL)
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if ((client->state == MODBUS_CLIENT_WAIT_RESPONSE) &&
        ((now_us - client->started_us) >= client->timeout_us))
    {
        return fail(client, MODBUS_TIMEOUT);
    }

    return client->result;
}

Modbus_Result_t Modbus_Client_AcceptResponse(
    Modbus_Client_t *client,
    const uint8_t *frame,
    size_t length,
    uint32_t now_us)
{
    if ((client == NULL) || (frame == NULL))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (client->state != MODBUS_CLIENT_WAIT_RESPONSE)
    {
        return MODBUS_INVALID_STATE;
    }

    if (Modbus_Client_Process(client, now_us) == MODBUS_TIMEOUT)
    {
        return MODBUS_TIMEOUT;
    }

    Modbus_RTU_FrameView_t view;

    const Modbus_Result_t result =
        Modbus_RTU_Decode(frame, length, &view);

    if (result != MODBUS_OK)
    {
        return result;
    }

    if (view.address != client->address)
    {
        return MODBUS_INVALID_ADDRESS;
    }

    if (view.is_exception)
    {
        const uint8_t expected = (uint8_t)(
            client->function | MODBUS_EXCEPTION_MASK);

        if (view.function != expected)
        {
            return MODBUS_INVALID_FUNCTION;
        }

        if (view.data[0] == 0U)
        {
            return MODBUS_INVALID_ARGUMENT;
        }

        client->exception_code = view.data[0];

        return fail(client, MODBUS_EXCEPTION);
    }

    if (view.function != client->function)
    {
        return MODBUS_INVALID_FUNCTION;
    }

    if (view.function == MODBUS_FC_READ_HOLDING_REGISTERS)
    {
        const size_t bytes = (size_t)client->quantity * 2U;

        if ((view.data_length != bytes + 1U) ||
            ((size_t)view.data[0] != bytes))
        {
            return MODBUS_INVALID_LENGTH;
        }

        for (size_t i = 0U; i < (size_t)client->quantity; ++i)
        {
            client->values[i] =
                read_be16(&view.data[1U + i * 2U]);
        }

        client->value_count = (size_t)client->quantity;
    }
    else
    {
        if (view.data_length != 4U)
        {
            return MODBUS_INVALID_LENGTH;
        }

        const uint16_t expected =
            (view.function == MODBUS_FC_WRITE_SINGLE_REGISTER) ?
            client->single_value : client->quantity;

        if ((read_be16(view.data) != client->start_register) ||
            (read_be16(&view.data[2]) != expected))
        {
            return MODBUS_INVALID_ARGUMENT;
        }
    }

    client->state = MODBUS_CLIENT_COMPLETE;
    client->result = MODBUS_OK;

    return MODBUS_OK;
}

Modbus_Result_t Modbus_Client_NotifyTransportError(
    Modbus_Client_t *client)
{
    if (client == NULL)
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (!active(client))
    {
        return MODBUS_INVALID_STATE;
    }

    return fail(client, MODBUS_TRANSPORT_ERROR);
}

Modbus_Result_t Modbus_Client_Reset(
    Modbus_Client_t *client)
{
    if (client == NULL)
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (active(client))
    {
        return MODBUS_BUSY;
    }

    Modbus_Client_Init(client);

    return MODBUS_OK;
}