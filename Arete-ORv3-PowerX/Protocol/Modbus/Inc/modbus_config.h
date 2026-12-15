#ifndef ARETE_MODBUS_CONFIG_H
#define ARETE_MODBUS_CONFIG_H

#include "modbus_types.h"

#define MODBUS_ADDRESS_BROADCAST UINT8_C(0)
#define MODBUS_ADDRESS_MIN       UINT8_C(1)
#define MODBUS_ADDRESS_MAX       UINT8_C(247)

#define MODBUS_RTU_ADDRESS_SIZE  1U
#define MODBUS_RTU_CRC_SIZE      2U

#define MODBUS_PDU_MIN_SIZE      1U
#define MODBUS_PDU_MAX_SIZE      253U

#define MODBUS_RTU_MIN_ADU_SIZE  4U
#define MODBUS_RTU_MAX_ADU_SIZE  256U
#define MODBUS_RTU_MAX_DATA_SIZE 252U

#define MODBUS_MAX_READ_REGISTERS  125U
#define MODBUS_MAX_WRITE_REGISTERS 123U

/*
 * Protocol limits only.
 * Product addresses, roles, register maps and timeout
 * values are configured by higher layers.
 */

#endif