#ifndef DAISY_TYPES_H
#define DAISY_TYPES_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Internal software types only.
 * These values are not serialized wire fields.
 */

typedef enum
{
    DAISY_STATUS_OK = 0,
    DAISY_STATUS_INVALID_ARGUMENT,
    DAISY_STATUS_UNKNOWN_SHELF,
    DAISY_STATUS_NOT_AVAILABLE
} Daisy_Status_t;

typedef enum
{
    DAISY_SHELF_UNKNOWN = 0,
    DAISY_SHELF_PSU,
    DAISY_SHELF_BBU
} Daisy_ShelfType_t;

typedef enum
{
    DAISY_NODE_UNKNOWN = 0,
    DAISY_NODE_FIRST,
    DAISY_NODE_NON_FIRST_CANDIDATE
} Daisy_NodeRole_t;

typedef enum
{
    DAISY_ADDRESS_INVALID = 0,
    DAISY_ADDRESS_VALID
} Daisy_AddressValidity_t;

typedef struct
{
    Daisy_ShelfType_t shelf_type;
    Daisy_NodeRole_t node_role;
    Daisy_AddressValidity_t address_validity;
} Daisy_Identity_t;

#endif
