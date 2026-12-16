#include "daisy_topology.h"

#include <stddef.h>

Daisy_Status_t Daisy_Topology_Init(
    Daisy_Topology_t *topology)
{
    if (topology == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    topology->position = 0U;
    topology->psu_count = 0U;
    topology->bbu_count = 0U;

    return DAISY_STATUS_OK;
}

bool Daisy_Topology_IsConsistent(
    const Daisy_Topology_t *topology)
{
    if (topology == NULL)
    {
        return false;
    }

    const uint32_t total =
        (uint32_t)topology->psu_count +
        (uint32_t)topology->bbu_count;

    return total == (uint32_t)topology->position;
}

Daisy_Status_t Daisy_Topology_Append(
    Daisy_Topology_t *topology,
    Daisy_ShelfType_t shelf_type)
{
    if (topology == NULL)
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if ((shelf_type != DAISY_SHELF_PSU) &&
        (shelf_type != DAISY_SHELF_BBU))
    {
        return DAISY_STATUS_UNKNOWN_SHELF;
    }

    if (!Daisy_Topology_IsConsistent(topology))
    {
        return DAISY_STATUS_INVALID_ARGUMENT;
    }

    if (topology->position == UINT16_MAX)
    {
        return DAISY_STATUS_NOT_AVAILABLE;
    }

    if (shelf_type == DAISY_SHELF_PSU)
    {
        ++topology->psu_count;
    }
    else
    {
        ++topology->bbu_count;
    }

    ++topology->position;

    return DAISY_STATUS_OK;
}
