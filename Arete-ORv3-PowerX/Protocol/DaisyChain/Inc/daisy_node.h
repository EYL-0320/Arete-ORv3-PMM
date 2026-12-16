#ifndef DAISY_NODE_H
#define DAISY_NODE_H

#include "daisy_identity.h"

/*
 * Internal lifecycle states.
 * Not OCP wire protocol values.
 */

typedef enum
{
    DAISY_NODE_STATE_UNINITIALIZED = 0,
    DAISY_NODE_STATE_WAIT_IDENTITY,
    DAISY_NODE_STATE_IDENTITY_READY,
    DAISY_NODE_STATE_FAULT
} Daisy_NodeState_t;

typedef enum
{
    DAISY_NODE_FAULT_NONE = 0,
    DAISY_NODE_FAULT_INVALID_IDENTITY,
    DAISY_NODE_FAULT_IDENTITY_CHANGED,
    DAISY_NODE_FAULT_EXTERNAL
} Daisy_NodeFault_t;

typedef struct
{
    Daisy_NodeState_t state;
    Daisy_NodeFault_t fault;
    Daisy_Identity_t identity;
} Daisy_NodeContext_t;

/*
 * Caller-owned context.
 * Main-context use only.
 * Init requires fresh or explicitly discarded storage.
 * No hardware or address allocation is performed.
 */

Daisy_Status_t Daisy_Node_Init(
    Daisy_NodeContext_t *node);

Daisy_Status_t Daisy_Node_SetIdentity(
    Daisy_NodeContext_t *node,
    uint8_t raw_shelf_id,
    bool a2_high);

Daisy_Status_t Daisy_Node_Invalidate(
    Daisy_NodeContext_t *node);

Daisy_Status_t Daisy_Node_Reset(
    Daisy_NodeContext_t *node);

Daisy_Status_t Daisy_Node_GetIdentity(
    const Daisy_NodeContext_t *node,
    Daisy_Identity_t *identity);

#endif
