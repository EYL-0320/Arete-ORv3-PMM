#include "daisy_address.h"

#include <stddef.h>
#include <string.h>

static void clear_candidate(
    Daisy_AddressCandidate_t *candidate)
{
    memset(candidate, 0, sizeof(*candidate));
}

static void clear_context_candidate(
    Daisy_AddressContext_t *context)
{
    clear_candidate(&context->candidate);
    context->candidate_available = false;
}

static bool candidate_in_range(
    const Daisy_AddressCandidate_t *candidate)
{
    if ((candidate->modbus_address <
         DAISY_ADDRESS_MODBUS_MIN) ||
        (candidate->modbus_address >
         DAISY_ADDRESS_MODBUS_MAX))
    {
        return false;
    }

    switch (candidate->shelf_type)
    {
        case DAISY_SHELF_PSU:
            return (!candidate->has_bbu_address) &&
                   (candidate->bbu_address == 0U);

        case DAISY_SHELF_BBU:
            return candidate->has_bbu_address &&
                   (candidate->bbu_address <=
                    DAISY_ADDRESS_BBU_MAX);

        default:
            return false;
    }
}

Daisy_Status_t Daisy_Address_Init(
    Daisy_AddressContext_t *context)
{
    if (context == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    memset(context, 0, sizeof(*context));
    context->initialized = true;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Address_SetCandidate(
    Daisy_AddressContext_t *context,
    const Daisy_AddressCandidate_t *candidate)
{
    Daisy_AddressCandidate_t incoming;

    if (context == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (!context->initialized)
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    if (candidate == NULL)
    {
        clear_context_candidate(context);
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    /*
     * Copy before invalidation to support exact input aliasing.
     */
    incoming = *candidate;

    clear_context_candidate(context);

    if (!candidate_in_range(&incoming))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    context->candidate = incoming;
    context->candidate_available = true;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Address_GetCandidate(
    const Daisy_AddressContext_t *context,
    Daisy_AddressCandidate_t *candidate)
{
    if (candidate == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((context != NULL) &&
        (candidate == &context->candidate))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    clear_candidate(candidate);

    if (context == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((!context->initialized) ||
        (!context->candidate_available))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    if (!candidate_in_range(&context->candidate))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    *candidate = context->candidate;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Address_Invalidate(
    Daisy_AddressContext_t *context)
{
    if (context == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (!context->initialized)
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    clear_context_candidate(context);

    return DAISY_STATUS_OK;
}

bool Daisy_Address_IsValid(
    const Daisy_AddressContext_t *context)
{
    (void)context;

    return false;
}
