#include "daisy_monitor.h"
#include "daisy_config.h"

#include <stddef.h>

static void clear_candidate(
    Daisy_MonitorContext_t *monitor)
{
    monitor->stable_samples = 0U;
    monitor->candidate_shelf_id = 0U;
    monitor->candidate_a2_high = false;
}

static void enter_fault(
    Daisy_MonitorContext_t *monitor,
    Daisy_MonitorFault_t fault)
{
    (void)Daisy_Node_Invalidate(&monitor->node);

    clear_candidate(monitor);

    monitor->fault = fault;
    monitor->state = DAISY_MONITOR_FAULT;
}

static bool valid_shelf_id(uint8_t raw_shelf_id)
{
    return
        (raw_shelf_id == DAISY_SHELF_ID_PSU) ||
        (raw_shelf_id == DAISY_SHELF_ID_BBU);
}

Daisy_Status_t Daisy_Monitor_Init(
    Daisy_MonitorContext_t *monitor,
    uint16_t required_samples)
{
    Daisy_Status_t status;

    if ((monitor == NULL) ||
        (required_samples == 0U))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    status = Daisy_Node_Init(&monitor->node);

    if (status != DAISY_STATUS_OK)
    {
        return status;
    }

    monitor->required_samples = required_samples;
    monitor->fault = DAISY_MONITOR_FAULT_NONE;
    monitor->state = DAISY_MONITOR_QUALIFYING;

    clear_candidate(monitor);

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Monitor_PushSample(
    Daisy_MonitorContext_t *monitor,
    const Daisy_IdentitySample_t *sample)
{
    Daisy_Status_t status;

    if ((monitor == NULL) || (sample == NULL))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((monitor->state != DAISY_MONITOR_QUALIFYING) &&
        (monitor->state != DAISY_MONITOR_READY))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    if (!sample->valid)
    {
        enter_fault(
            monitor,
            DAISY_MONITOR_FAULT_SAMPLE_INVALID);

        return DAISY_STATUS_NOT_AVAILABLE;
    }

    if (!valid_shelf_id(sample->raw_shelf_id))
    {
        status = Daisy_Node_SetIdentity(
            &monitor->node,
            sample->raw_shelf_id,
            sample->a2_high);

        enter_fault(
            monitor,
            DAISY_MONITOR_FAULT_NODE_REJECTED);

        return status;
    }

    /*
     * Once identity is ready, any changed logical
     * identity is rejected immediately by the node.
     */
    if (monitor->state == DAISY_MONITOR_READY)
    {
        status = Daisy_Node_SetIdentity(
            &monitor->node,
            sample->raw_shelf_id,
            sample->a2_high);

        if (status != DAISY_STATUS_OK)
        {
            enter_fault(
                monitor,
                DAISY_MONITOR_FAULT_NODE_REJECTED);
        }

        return status;
    }

    /*
     * Initial qualification requires consecutive
     * matching samples.
     */
    if ((monitor->stable_samples == 0U) ||
        (monitor->candidate_shelf_id !=
            sample->raw_shelf_id) ||
        (monitor->candidate_a2_high !=
            sample->a2_high))
    {
        monitor->candidate_shelf_id =
            sample->raw_shelf_id;

        monitor->candidate_a2_high =
            sample->a2_high;

        monitor->stable_samples = 1U;
    }
    else if (monitor->stable_samples <
             monitor->required_samples)
    {
        ++monitor->stable_samples;
    }

    if (monitor->stable_samples <
        monitor->required_samples)
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    status = Daisy_Node_SetIdentity(
        &monitor->node,
        monitor->candidate_shelf_id,
        monitor->candidate_a2_high);

    if (status != DAISY_STATUS_OK)
    {
        enter_fault(
            monitor,
            DAISY_MONITOR_FAULT_NODE_REJECTED);

        return status;
    }

    monitor->state = DAISY_MONITOR_READY;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Monitor_GetIdentity(
    const Daisy_MonitorContext_t *monitor,
    Daisy_Identity_t *identity)
{
    if (identity == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((monitor != NULL) &&
        (identity == &monitor->node.identity))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    identity->shelf_type = DAISY_SHELF_UNKNOWN;
    identity->node_role = DAISY_NODE_UNKNOWN;
    identity->address_validity = DAISY_ADDRESS_INVALID;

    if (monitor == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (monitor->state != DAISY_MONITOR_READY)
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    return Daisy_Node_GetIdentity(
        &monitor->node,
        identity);
}

Daisy_Status_t Daisy_Monitor_Reset(
    Daisy_MonitorContext_t *monitor)
{
    Daisy_Status_t status;

    if (monitor == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((monitor->state != DAISY_MONITOR_QUALIFYING) &&
        (monitor->state != DAISY_MONITOR_READY) &&
        (monitor->state != DAISY_MONITOR_FAULT))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    if (monitor->required_samples == 0U)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    status = Daisy_Node_Reset(&monitor->node);

    if (status != DAISY_STATUS_OK)
    {
        return status;
    }

    clear_candidate(monitor);

    monitor->fault = DAISY_MONITOR_FAULT_NONE;
    monitor->state = DAISY_MONITOR_QUALIFYING;

    return DAISY_STATUS_OK;
}
