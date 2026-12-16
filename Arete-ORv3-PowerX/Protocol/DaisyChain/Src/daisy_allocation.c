#include "daisy_allocation.h"

#include <stdbool.h>
#include <string.h>

static bool shelf_supported(
    Daisy_ShelfType_t shelf_type)
{
    return (shelf_type == DAISY_SHELF_PSU) ||
           (shelf_type == DAISY_SHELF_BBU);
}

Daisy_Status_t Daisy_Allocation_Validate(
    const Daisy_AllocationEntry_t *entries,
    size_t count)
{
    Daisy_AddressContext_t address;

    if ((entries == NULL) ||
        (count == 0U) ||
        (count > DAISY_ALLOCATION_MAX_ENTRIES))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (Daisy_Address_Init(&address) != DAISY_STATUS_OK)
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    for (size_t i = 0U; i < count; ++i)
    {
        const Daisy_AllocationEntry_t *current =
            &entries[i];

        if (current->position == 0U)
        {
            return DAISY_STATUS_INVALID_ARGUMENT;
        }

        if (Daisy_Address_SetCandidate(
                &address,
                &current->candidate) != DAISY_STATUS_OK)
        {
            return DAISY_STATUS_INVALID_ARGUMENT;
        }

        for (size_t j = 0U; j < i; ++j)
        {
            const Daisy_AllocationEntry_t *previous =
                &entries[j];

            if (current->position == previous->position)
            {
                return DAISY_STATUS_INVALID_ARGUMENT;
            }

            if (current->candidate.modbus_address ==
                previous->candidate.modbus_address)
            {
                return DAISY_STATUS_INVALID_ARGUMENT;
            }

            if (current->candidate.has_bbu_address &&
                previous->candidate.has_bbu_address &&
                (current->candidate.bbu_address ==
                 previous->candidate.bbu_address))
            {
                return DAISY_STATUS_INVALID_ARGUMENT;
            }
        }
    }

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Allocation_Lookup(
    const Daisy_AllocationEntry_t *entries,
    size_t count,
    uint16_t position,
    Daisy_ShelfType_t shelf_type,
    Daisy_AddressCandidate_t *candidate)
{
    if (candidate == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    /*
     * Reject exact output aliasing with table candidates.
     * Arbitrary overlapping objects remain unsupported.
     */
    if ((entries != NULL) &&
        (count <= DAISY_ALLOCATION_MAX_ENTRIES))
    {
        for (size_t i = 0U; i < count; ++i)
        {
            if (candidate == &entries[i].candidate)
            {
                return DAISY_STATUS_INVALID_ARGUMENT;
            }
        }
    }

    memset(candidate, 0, sizeof(*candidate));

    if ((position == 0U) ||
        (!shelf_supported(shelf_type)))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    const Daisy_Status_t status =
        Daisy_Allocation_Validate(entries, count);

    if (status != DAISY_STATUS_OK)
    {
        return status;
    }

    for (size_t i = 0U; i < count; ++i)
    {
        if (entries[i].position == position)
        {
            if (entries[i].candidate.shelf_type != shelf_type)
            {
                return DAISY_STATUS_NOT_AVAILABLE;
            }

            *candidate = entries[i].candidate;

            return DAISY_STATUS_OK;
        }
    }

    return DAISY_STATUS_NOT_AVAILABLE;
}
