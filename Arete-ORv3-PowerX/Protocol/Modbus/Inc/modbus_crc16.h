#ifndef ARETE_MODBUS_CRC16_H
#define ARETE_MODBUS_CRC16_H

#include "modbus_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MODBUS_CRC16_INITIAL    UINT16_C(0xFFFF)
#define MODBUS_CRC16_POLYNOMIAL UINT16_C(0xA001)

/*
 * Incremental CRC calculation.
 * NULL data is allowed only when length is zero.
 * Invalid arguments leave the output unchanged.
 */
bool Modbus_CRC16_Update(
    uint16_t initial,
    const uint8_t *data,
    size_t length,
    uint16_t *crc);

/*
 * Calculate CRC-16/MODBUS with initial value 0xFFFF.
 * Zero-length input produces 0xFFFF.
 */
bool Modbus_CRC16_Calculate(
    const uint8_t *data,
    size_t length,
    uint16_t *crc);

/*
 * Validate a complete RTU ADU including its wire CRC.
 * CRC bytes are ordered low byte then high byte.
 */
bool Modbus_CRC16_Verify(
    const uint8_t *frame,
    size_t length);

#ifdef __cplusplus
}
#endif

#endif