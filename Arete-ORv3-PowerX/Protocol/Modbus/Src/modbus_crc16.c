#include "modbus_crc16.h"
#include "modbus_config.h"

bool Modbus_CRC16_Update(
    uint16_t initial,
    const uint8_t *data,
    size_t length,
    uint16_t *crc)
{
    if ((crc == NULL) ||
        ((data == NULL) && (length != 0U)))
    {
        return false;
    }

    uint16_t value = initial;

    for (size_t i = 0U; i < length; ++i)
    {
        value = (uint16_t)(value ^ data[i]);

        for (unsigned int bit = 0U; bit < 8U; ++bit)
        {
            const bool low_bit =
                (value & UINT16_C(1)) != 0U;

            value = (uint16_t)(value >> 1U);

            if (low_bit)
            {
                value = (uint16_t)(
                    value ^ MODBUS_CRC16_POLYNOMIAL);
            }
        }
    }

    *crc = value;
    return true;
}

bool Modbus_CRC16_Calculate(
    const uint8_t *data,
    size_t length,
    uint16_t *crc)
{
    return Modbus_CRC16_Update(
        MODBUS_CRC16_INITIAL,
        data,
        length,
        crc);
}

bool Modbus_CRC16_Verify(
    const uint8_t *frame,
    size_t length)
{
    if ((frame == NULL) ||
        (length < MODBUS_RTU_MIN_ADU_SIZE) ||
        (length > MODBUS_RTU_MAX_ADU_SIZE))
    {
        return false;
    }

    uint16_t calculated = 0U;

    if (!Modbus_CRC16_Calculate(
            frame,
            length - MODBUS_RTU_CRC_SIZE,
            &calculated))
    {
        return false;
    }

    const uint16_t received = (uint16_t)(
        (uint16_t)frame[length - 2U] |
        ((uint16_t)frame[length - 1U] << 8U));

    return calculated == received;
}