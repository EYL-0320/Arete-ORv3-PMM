#ifndef DAISY_ADDRESS_RUNTIME_H
#define DAISY_ADDRESS_RUNTIME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "daisy_types.h"
#include "daisy_address.h"
#include "daisy_topology.h"
#include "daisy_allocation.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    DAISY_AR_UNINITIALIZED = 0,
    DAISY_AR_WAIT_IDENTITY,
    DAISY_AR_WAIT_ALLOCATION,
    DAISY_AR_CANDIDATE_READY,
    DAISY_AR_FAULT
} Daisy_AddressRuntimeState_t;

typedef enum
{
    DAISY_AR_FAULT_NONE = 0,
    DAISY_AR_FAULT_IDENTITY,
    DAISY_AR_FAULT_TOPOLOGY,
    DAISY_AR_FAULT_ALLOCATION,
    DAISY_AR_FAULT_EXTERNAL
} Daisy_AddressRuntimeFault_t;

/*
 * Main-context software candidate lifecycle.
 * This context does not authorize hardware addresses.
 */
typedef struct
{
    Daisy_AddressRuntimeState_t state;
    Daisy_AddressRuntimeFault_t fault;
    Daisy_Identity_t identity;
    Daisy_Topology_t topology;
    Daisy_AddressCandidate_t candidate;
} Daisy_AddressRuntime_t;

/* Init is for a fresh context only. */
Daisy_Status_t Daisy_AddressRuntime_Init(
    Daisy_AddressRuntime_t *runtime);

/*
 * Identity is supplied by the caller.
 * A changed identity latches a fault.
 * Input must not overlap runtime.
 */
Daisy_Status_t Daisy_AddressRuntime_BindIdentity(
    Daisy_AddressRuntime_t *runtime,
    const Daisy_Identity_t *identity);

/*
 * The caller supplies the logical topology ending
 * at this node and an immutable synthetic table.
 * Input objects must not overlap runtime.
 */
Daisy_Status_t Daisy_AddressRuntime_Allocate(
    Daisy_AddressRuntime_t *runtime,
    const Daisy_Topology_t *topology,
    const Daisy_AllocationEntry_t *entries,
    size_t count);

/*
 * Returns a software candidate, never an approved
 * production address.
 * Output must not overlap runtime.
 */
Daisy_Status_t Daisy_AddressRuntime_GetCandidate(
    const Daisy_AddressRuntime_t *runtime,
    Daisy_AddressCandidate_t *candidate);

Daisy_Status_t Daisy_AddressRuntime_Invalidate(
    Daisy_AddressRuntime_t *runtime);

Daisy_Status_t Daisy_AddressRuntime_Reset(
    Daisy_AddressRuntime_t *runtime);

/* Production address gate is deliberately closed. */
bool Daisy_AddressRuntime_IsProductionValid(
    const Daisy_AddressRuntime_t *runtime);

#ifdef __cplusplus
}
#endif

#endif
