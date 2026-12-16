#ifndef DAISY_MONITOR_H
#define DAISY_MONITOR_H

#include "daisy_node.h"

typedef enum
{
    DAISY_MONITOR_UNINITIALIZED = 0,
    DAISY_MONITOR_QUALIFYING,
    DAISY_MONITOR_READY,
    DAISY_MONITOR_FAULT
} Daisy_MonitorState_t;

typedef enum
{
    DAISY_MONITOR_FAULT_NONE = 0,
    DAISY_MONITOR_FAULT_SAMPLE_INVALID,
    DAISY_MONITOR_FAULT_NODE_REJECTED
} Daisy_MonitorFault_t;

typedef struct
{
    uint8_t raw_shelf_id;
    bool a2_high;
    bool valid;
} Daisy_IdentitySample_t;

typedef struct
{
    Daisy_NodeContext_t node;
    Daisy_MonitorState_t state;
    Daisy_MonitorFault_t fault;

    uint16_t required_samples;
    uint16_t stable_samples;

    uint8_t candidate_shelf_id;
    bool candidate_a2_high;
} Daisy_MonitorContext_t;

/*
 * Main-context only.
 *
 * Caller owns the context and must not modify its fields.
 * Init requires fresh or explicitly discarded storage.
 *
 * required_samples is an application policy, not an
 * OCP-defined timing requirement.
 *
 * Each call to PushSample must represent a distinct
 * acquisition from the external input provider.
 */

Daisy_Status_t Daisy_Monitor_Init(
    Daisy_MonitorContext_t *monitor,
    uint16_t required_samples);

Daisy_Status_t Daisy_Monitor_PushSample(
    Daisy_MonitorContext_t *monitor,
    const Daisy_IdentitySample_t *sample);

Daisy_Status_t Daisy_Monitor_GetIdentity(
    const Daisy_MonitorContext_t *monitor,
    Daisy_Identity_t *identity);

Daisy_Status_t Daisy_Monitor_Reset(
    Daisy_MonitorContext_t *monitor);

#endif
