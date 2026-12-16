#ifndef DAISY_RUNTIME_H
#define DAISY_RUNTIME_H

#include "daisy_monitor.h"

typedef enum
{
    DAISY_RUNTIME_UNINITIALIZED = 0,
    DAISY_RUNTIME_WAIT_SAMPLE,
    DAISY_RUNTIME_QUALIFYING,
    DAISY_RUNTIME_READY,
    DAISY_RUNTIME_FAULT
} Daisy_RuntimeState_t;

typedef enum
{
    DAISY_RUNTIME_FAULT_NONE = 0,
    DAISY_RUNTIME_FAULT_SEQUENCE,
    DAISY_RUNTIME_FAULT_TIMEOUT,
    DAISY_RUNTIME_FAULT_CLOCK,
    DAISY_RUNTIME_FAULT_MONITOR
} Daisy_RuntimeFault_t;

typedef struct
{
    Daisy_MonitorContext_t monitor;

    Daisy_RuntimeState_t state;
    Daisy_RuntimeFault_t fault;

    uint32_t expected_sequence;
    uint32_t timeout_us;
    uint32_t last_sample_us;
    uint32_t last_observed_us;
} Daisy_RuntimeContext_t;

/*
 * Pure software, main-context only.
 *
 * Caller must not modify context fields.
 * Init requires fresh or explicitly discarded storage.
 *
 * now_us must come from one monotonic wrapping clock.
 * Consecutive observations must be less than 2^31 us apart.
 *
 * AcceptSample requires a newly acquired coherent sample.
 * Sequence numbers are local software metadata, not
 * serialized wire protocol fields.
 *
 * timeout_us is application policy, not an OCP requirement.
 *
 * No hardware access, address allocation or automatic TX.
 */

Daisy_Status_t Daisy_Runtime_Init(
    Daisy_RuntimeContext_t *runtime,
    uint16_t required_samples,
    uint32_t timeout_us,
    uint32_t first_sequence,
    uint32_t now_us);

Daisy_Status_t Daisy_Runtime_AcceptSample(
    Daisy_RuntimeContext_t *runtime,
    const Daisy_IdentitySample_t *sample,
    uint32_t sequence,
    uint32_t now_us);

Daisy_Status_t Daisy_Runtime_Process(
    Daisy_RuntimeContext_t *runtime,
    uint32_t now_us);

Daisy_Status_t Daisy_Runtime_GetIdentity(
    Daisy_RuntimeContext_t *runtime,
    uint32_t now_us,
    Daisy_Identity_t *identity);

Daisy_Status_t Daisy_Runtime_Reset(
    Daisy_RuntimeContext_t *runtime,
    uint32_t first_sequence,
    uint32_t now_us);

#endif
