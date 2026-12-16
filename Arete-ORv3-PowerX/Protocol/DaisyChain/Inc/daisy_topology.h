#ifndef DAISY_TOPOLOGY_H
#define DAISY_TOPOLOGY_H

#include <stdbool.h>
#include <stdint.h>

#include "daisy_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Internal logical counters only.
 * UINT16_MAX is a software representation limit,
 * not an approved physical chain length.
 */
typedef struct
{
    uint16_t position;
    uint16_t psu_count;
    uint16_t bbu_count;
} Daisy_Topology_t;

Daisy_Status_t Daisy_Topology_Init(
    Daisy_Topology_t *topology);

bool Daisy_Topology_IsConsistent(
    const Daisy_Topology_t *topology);

/*
 * Append one logical node.
 * Invalid input leaves the topology unchanged.
 * No physical topology discovery is performed.
 */
Daisy_Status_t Daisy_Topology_Append(
    Daisy_Topology_t *topology,
    Daisy_ShelfType_t shelf_type);

#ifdef __cplusplus
}
#endif

#endif
