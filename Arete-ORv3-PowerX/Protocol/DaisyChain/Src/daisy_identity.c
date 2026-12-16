#include "daisy_identity.h"
#include "daisy_config.h"

#include <stddef.h>

Daisy_Status_t Daisy_Identity_DecodeShelfType(
    uint8_t raw_shelf_id,
    Daisy_ShelfType_t *shelf_type)
{
    if (shelf_type == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    *shelf_type = DAISY_SHELF_UNKNOWN;

    if (raw_shelf_id > DAISY_SHELF_ID_MAX)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    switch (raw_shelf_id)
    {
        case DAISY_SHELF_ID_PSU:
            *shelf_type = DAISY_SHELF_PSU;
            return DAISY_STATUS_OK;

        case DAISY_SHELF_ID_BBU:
            *shelf_type = DAISY_SHELF_BBU;
            return DAISY_STATUS_OK;

        default:
            return DAISY_STATUS_UNKNOWN_SHELF;
    }
}

Daisy_NodeRole_t Daisy_Identity_DecodeNodeRole(
    bool a2_high)
{
    return a2_high
        ? DAISY_NODE_FIRST
        : DAISY_NODE_NON_FIRST_CANDIDATE;
}

Daisy_Status_t Daisy_Identity_Evaluate(
    uint8_t raw_shelf_id,
    bool a2_high,
    Daisy_Identity_t *identity)
{
    Daisy_Status_t status;

    if (identity == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    identity->shelf_type = DAISY_SHELF_UNKNOWN;
    identity->node_role = DAISY_NODE_UNKNOWN;
    identity->address_validity = DAISY_ADDRESS_INVALID;

    status = Daisy_Identity_DecodeShelfType(
        raw_shelf_id,
        &identity->shelf_type);

    if (status != DAISY_STATUS_OK)
    {
        return status;
    }

    identity->node_role =
        Daisy_Identity_DecodeNodeRole(a2_high);

    /*
     * Identifying a shelf or first node does not
     * establish a valid Modbus or CAN address.
     */

    return DAISY_STATUS_OK;
}
