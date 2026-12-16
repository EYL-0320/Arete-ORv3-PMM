#include "daisy_address_runtime.h"

#include <string.h>

static bool active_state(
    Daisy_AddressRuntimeState_t state)
{
    return (state == DAISY_AR_WAIT_IDENTITY) ||
           (state == DAISY_AR_WAIT_ALLOCATION) ||
           (state == DAISY_AR_CANDIDATE_READY);
}

static void clear_candidate(
    Daisy_AddressRuntime_t *runtime)
{
    memset(&runtime->candidate, 0,
           sizeof(runtime->candidate));

    memset(&runtime->topology, 0,
           sizeof(runtime->topology));

    runtime->identity.address_validity =
        DAISY_ADDRESS_INVALID;
}

static void enter_fault(
    Daisy_AddressRuntime_t *runtime,
    Daisy_AddressRuntimeFault_t fault)
{
    if (runtime->state != DAISY_AR_FAULT)
    {
        runtime->fault = fault;
    }

    clear_candidate(runtime);

    runtime->identity.shelf_type =
        DAISY_SHELF_UNKNOWN;

    runtime->identity.node_role =
        DAISY_NODE_UNKNOWN;

    runtime->state = DAISY_AR_FAULT;
}

static bool identity_supported(
    const Daisy_Identity_t *identity)
{
    const bool shelf_ok =
        (identity->shelf_type == DAISY_SHELF_PSU) ||
        (identity->shelf_type == DAISY_SHELF_BBU);

    const bool role_ok =
        (identity->node_role == DAISY_NODE_FIRST) ||
        (identity->node_role ==
         DAISY_NODE_NON_FIRST_CANDIDATE);

    return shelf_ok && role_ok &&
           (identity->address_validity ==
            DAISY_ADDRESS_INVALID);
}

Daisy_Status_t Daisy_AddressRuntime_Init(
    Daisy_AddressRuntime_t *runtime)
{
    if (runtime == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    memset(runtime, 0, sizeof(*runtime));

    runtime->state = DAISY_AR_WAIT_IDENTITY;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_AddressRuntime_BindIdentity(
    Daisy_AddressRuntime_t *runtime,
    const Daisy_Identity_t *identity)
{
    if ((runtime == NULL) || (identity == NULL))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (identity == &runtime->identity)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (!active_state(runtime->state))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    if (!identity_supported(identity))
    {
        enter_fault(runtime, DAISY_AR_FAULT_IDENTITY);

        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (runtime->state != DAISY_AR_WAIT_IDENTITY)
    {
        if ((runtime->identity.shelf_type !=
             identity->shelf_type) ||
            (runtime->identity.node_role !=
             identity->node_role))
        {
            enter_fault(
                runtime, DAISY_AR_FAULT_IDENTITY);

            return DAISY_STATUS_NOT_AVAILABLE;
        }

        return DAISY_STATUS_OK;
    }

    runtime->identity = *identity;

    clear_candidate(runtime);

    runtime->state = DAISY_AR_WAIT_ALLOCATION;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_AddressRuntime_Allocate(
    Daisy_AddressRuntime_t *runtime,
    const Daisy_Topology_t *topology,
    const Daisy_AllocationEntry_t *entries,
    size_t count)
{
    Daisy_AddressCandidate_t candidate;

    if ((runtime == NULL) ||
        (topology == NULL) ||
        (entries == NULL))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (topology == &runtime->topology)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (runtime->state != DAISY_AR_WAIT_ALLOCATION)
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    if ((!Daisy_Topology_IsConsistent(topology)) ||
        (topology->position == 0U) ||
        ((runtime->identity.node_role ==
          DAISY_NODE_FIRST) &&
         (topology->position != 1U)) ||
        ((runtime->identity.node_role ==
          DAISY_NODE_NON_FIRST_CANDIDATE) &&
         (topology->position < 2U)) ||
        ((runtime->identity.shelf_type ==
          DAISY_SHELF_PSU) &&
         (topology->psu_count == 0U)) ||
        ((runtime->identity.shelf_type ==
          DAISY_SHELF_BBU) &&
         (topology->bbu_count == 0U)))
    {
        enter_fault(runtime, DAISY_AR_FAULT_TOPOLOGY);

        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    const Daisy_Status_t status =
        Daisy_Allocation_Lookup(
            entries,
            count,
            topology->position,
            runtime->identity.shelf_type,
            &candidate);

    if (status != DAISY_STATUS_OK)
    {
        enter_fault(
            runtime, DAISY_AR_FAULT_ALLOCATION);

        return status;
    }

    runtime->candidate = candidate;
    runtime->topology = *topology;

    runtime->identity.address_validity =
        DAISY_ADDRESS_INVALID;

    runtime->state = DAISY_AR_CANDIDATE_READY;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_AddressRuntime_GetCandidate(
    const Daisy_AddressRuntime_t *runtime,
    Daisy_AddressCandidate_t *candidate)
{
    if (candidate == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((runtime != NULL) &&
        (candidate == &runtime->candidate))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    memset(candidate, 0, sizeof(*candidate));

    if (runtime == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (runtime->state != DAISY_AR_CANDIDATE_READY)
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    *candidate = runtime->candidate;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_AddressRuntime_Invalidate(
    Daisy_AddressRuntime_t *runtime)
{
    if (runtime == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (runtime->state == DAISY_AR_FAULT)
    {
        return DAISY_STATUS_OK;
    }

    if (!active_state(runtime->state))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    enter_fault(runtime, DAISY_AR_FAULT_EXTERNAL);

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_AddressRuntime_Reset(
    Daisy_AddressRuntime_t *runtime)
{
    if (runtime == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((!active_state(runtime->state)) &&
        (runtime->state != DAISY_AR_FAULT))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    return Daisy_AddressRuntime_Init(runtime);
}

bool Daisy_AddressRuntime_IsProductionValid(
    const Daisy_AddressRuntime_t *runtime)
{
    (void)runtime;

    return false;
}
