#include "daisy_runtime.h"
#include "daisy_config.h"

#include <stddef.h>

static bool active_state(
    const Daisy_RuntimeContext_t *runtime)
{
    return
        (runtime->state == DAISY_RUNTIME_WAIT_SAMPLE) ||
        (runtime->state == DAISY_RUNTIME_QUALIFYING) ||
        (runtime->state == DAISY_RUNTIME_READY);
}

static void clear_identity(Daisy_Identity_t *identity)
{
    identity->shelf_type = DAISY_SHELF_UNKNOWN;
    identity->node_role = DAISY_NODE_UNKNOWN;
    identity->address_validity = DAISY_ADDRESS_INVALID;
}

static void enter_fault(
    Daisy_RuntimeContext_t *runtime,
    Daisy_RuntimeFault_t fault)
{
    const Daisy_IdentitySample_t invalid_sample =
    {
        0U,
        false,
        false
    };

    if (runtime->state == DAISY_RUNTIME_FAULT)
    {
        return;
    }

    /*
     * Invalidate the monitor through its public API.
     * An already latched monitor fault is preserved.
     */
    (void)Daisy_Monitor_PushSample(
        &runtime->monitor,
        &invalid_sample);

    runtime->fault = fault;
    runtime->state = DAISY_RUNTIME_FAULT;
}

static Daisy_Status_t check_time(
    Daisy_RuntimeContext_t *runtime,
    uint32_t now_us)
{
    uint32_t elapsed;

    if (!active_state(runtime))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    elapsed = now_us - runtime->last_observed_us;

    if (elapsed > (uint32_t)INT32_MAX)
    {
        enter_fault(
            runtime,
            DAISY_RUNTIME_FAULT_CLOCK);

        return DAISY_STATUS_NOT_AVAILABLE;
    }

    runtime->last_observed_us = now_us;

    elapsed = now_us - runtime->last_sample_us;

    if (elapsed >= runtime->timeout_us)
    {
        enter_fault(
            runtime,
            DAISY_RUNTIME_FAULT_TIMEOUT);

        return DAISY_STATUS_NOT_AVAILABLE;
    }

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Runtime_Init(
    Daisy_RuntimeContext_t *runtime,
    uint16_t required_samples,
    uint32_t timeout_us,
    uint32_t first_sequence,
    uint32_t now_us)
{
    Daisy_Status_t status;

    if ((runtime == NULL) ||
        (required_samples == 0U) ||
        (timeout_us == 0U) ||
        (timeout_us > (uint32_t)INT32_MAX))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    status = Daisy_Monitor_Init(
        &runtime->monitor,
        required_samples);

    if (status != DAISY_STATUS_OK)
    {
        return status;
    }

    runtime->expected_sequence = first_sequence;
    runtime->timeout_us = timeout_us;
    runtime->last_sample_us = now_us;
    runtime->last_observed_us = now_us;

    runtime->fault = DAISY_RUNTIME_FAULT_NONE;
    runtime->state = DAISY_RUNTIME_WAIT_SAMPLE;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Runtime_AcceptSample(
    Daisy_RuntimeContext_t *runtime,
    const Daisy_IdentitySample_t *sample,
    uint32_t sequence,
    uint32_t now_us)
{
    Daisy_Status_t status;

    if ((runtime == NULL) || (sample == NULL))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    status = check_time(runtime, now_us);

    if (status != DAISY_STATUS_OK)
    {
        return status;
    }

    if (sequence != runtime->expected_sequence)
    {
        enter_fault(
            runtime,
            DAISY_RUNTIME_FAULT_SEQUENCE);

        return DAISY_STATUS_NOT_AVAILABLE;
    }

    ++runtime->expected_sequence;

    status = Daisy_Monitor_PushSample(
        &runtime->monitor,
        sample);

    if (runtime->monitor.state == DAISY_MONITOR_FAULT)
    {
        enter_fault(
            runtime,
            DAISY_RUNTIME_FAULT_MONITOR);

        return status;
    }

    if ((status == DAISY_STATUS_OK) &&
        (runtime->monitor.state == DAISY_MONITOR_READY))
    {
        runtime->last_sample_us = now_us;
        runtime->state = DAISY_RUNTIME_READY;

        return DAISY_STATUS_OK;
    }

    if ((status == DAISY_STATUS_NOT_AVAILABLE) &&
        (runtime->monitor.state == DAISY_MONITOR_QUALIFYING))
    {
        runtime->last_sample_us = now_us;
        runtime->state = DAISY_RUNTIME_QUALIFYING;

        return DAISY_STATUS_NOT_AVAILABLE;
    }

    enter_fault(
        runtime,
        DAISY_RUNTIME_FAULT_MONITOR);

    return DAISY_STATUS_NOT_AVAILABLE;
}

Daisy_Status_t Daisy_Runtime_Process(
    Daisy_RuntimeContext_t *runtime,
    uint32_t now_us)
{
    Daisy_Status_t status;

    if (runtime == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    status = check_time(runtime, now_us);

    if (status != DAISY_STATUS_OK)
    {
        return status;
    }

    return
        (runtime->state == DAISY_RUNTIME_READY)
        ? DAISY_STATUS_OK
        : DAISY_STATUS_NOT_AVAILABLE;
}

Daisy_Status_t Daisy_Runtime_GetIdentity(
    Daisy_RuntimeContext_t *runtime,
    uint32_t now_us,
    Daisy_Identity_t *identity)
{
    Daisy_Status_t status;

    if (identity == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((runtime != NULL) &&
        (identity == &runtime->monitor.node.identity))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    clear_identity(identity);

    if (runtime == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    status = Daisy_Runtime_Process(
        runtime,
        now_us);

    if (status != DAISY_STATUS_OK)
    {
        return status;
    }

    status = Daisy_Monitor_GetIdentity(
        &runtime->monitor,
        identity);

    if (status != DAISY_STATUS_OK)
    {
        clear_identity(identity);

        enter_fault(
            runtime,
            DAISY_RUNTIME_FAULT_MONITOR);

        return status;
    }

    identity->address_validity = DAISY_ADDRESS_INVALID;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Runtime_Reset(
    Daisy_RuntimeContext_t *runtime,
    uint32_t first_sequence,
    uint32_t now_us)
{
    Daisy_Status_t status;

    if (runtime == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((!active_state(runtime)) &&
        (runtime->state != DAISY_RUNTIME_FAULT))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    if ((runtime->timeout_us == 0U) ||
        (runtime->timeout_us > (uint32_t)INT32_MAX))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    status = Daisy_Monitor_Reset(
        &runtime->monitor);

    if (status != DAISY_STATUS_OK)
    {
        return status;
    }

    runtime->expected_sequence = first_sequence;
    runtime->last_sample_us = now_us;
    runtime->last_observed_us = now_us;

    runtime->fault = DAISY_RUNTIME_FAULT_NONE;
    runtime->state = DAISY_RUNTIME_WAIT_SAMPLE;

    return DAISY_STATUS_OK;
}
