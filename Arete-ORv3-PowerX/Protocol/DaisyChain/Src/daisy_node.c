#include "daisy_node.h"

#include <stddef.h>

static void clear_identity(Daisy_Identity_t *identity)
{
    identity->shelf_type = DAISY_SHELF_UNKNOWN;
    identity->node_role = DAISY_NODE_UNKNOWN;
    identity->address_validity = DAISY_ADDRESS_INVALID;
}

static void enter_fault(
    Daisy_NodeContext_t *node,
    Daisy_NodeFault_t fault)
{
    clear_identity(&node->identity);
    node->fault = fault;
    node->state = DAISY_NODE_STATE_FAULT;
}

Daisy_Status_t Daisy_Node_Init(
    Daisy_NodeContext_t *node)
{
    if (node == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    clear_identity(&node->identity);
    node->fault = DAISY_NODE_FAULT_NONE;
    node->state = DAISY_NODE_STATE_WAIT_IDENTITY;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Node_SetIdentity(
    Daisy_NodeContext_t *node,
    uint8_t raw_shelf_id,
    bool a2_high)
{
    Daisy_Identity_t candidate;
    Daisy_Status_t status;

    if (node == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((node->state != DAISY_NODE_STATE_WAIT_IDENTITY) &&
        (node->state != DAISY_NODE_STATE_IDENTITY_READY))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    status = Daisy_Identity_Evaluate(
        raw_shelf_id,
        a2_high,
        &candidate);

    if (status != DAISY_STATUS_OK)
    {
        enter_fault(
            node,
            DAISY_NODE_FAULT_INVALID_IDENTITY);

        return status;
    }

    if (node->state == DAISY_NODE_STATE_IDENTITY_READY)
    {
        if ((node->identity.shelf_type != candidate.shelf_type) ||
            (node->identity.node_role != candidate.node_role))
        {
            enter_fault(
                node,
                DAISY_NODE_FAULT_IDENTITY_CHANGED);

            return DAISY_STATUS_NOT_AVAILABLE;
        }
    }

    node->identity = candidate;
    node->fault = DAISY_NODE_FAULT_NONE;
    node->state = DAISY_NODE_STATE_IDENTITY_READY;

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Node_Invalidate(
    Daisy_NodeContext_t *node)
{
    if (node == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (node->state == DAISY_NODE_STATE_FAULT)
    {
        return DAISY_STATUS_OK;
    }

    if ((node->state != DAISY_NODE_STATE_WAIT_IDENTITY) &&
        (node->state != DAISY_NODE_STATE_IDENTITY_READY))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    enter_fault(node, DAISY_NODE_FAULT_EXTERNAL);

    return DAISY_STATUS_OK;
}

Daisy_Status_t Daisy_Node_Reset(
    Daisy_NodeContext_t *node)
{
    if (node == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((node->state != DAISY_NODE_STATE_WAIT_IDENTITY) &&
        (node->state != DAISY_NODE_STATE_IDENTITY_READY) &&
        (node->state != DAISY_NODE_STATE_FAULT))
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    return Daisy_Node_Init(node);
}

Daisy_Status_t Daisy_Node_GetIdentity(
    const Daisy_NodeContext_t *node,
    Daisy_Identity_t *identity)
{
    if (identity == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (node == NULL)
    {
        clear_identity(identity);
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (identity == &node->identity)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    clear_identity(identity);

    if (node->state != DAISY_NODE_STATE_IDENTITY_READY)
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    *identity = node->identity;

    /*
     * No valid address may be published by this module.
     */

    identity->address_validity = DAISY_ADDRESS_INVALID;

    return DAISY_STATUS_OK;
}
