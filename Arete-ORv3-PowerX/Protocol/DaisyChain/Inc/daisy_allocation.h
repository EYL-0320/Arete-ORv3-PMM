#ifndef DAISY_ALLOCATION_H
#define DAISY_ALLOCATION_H

#include <stddef.h>
#include <stdint.h>

#include "daisy_address.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Synthetic, caller-supplied table entries.
 * These are not official wire fields.
 */
typedef struct
{
    uint16_t position;
    Daisy_AddressCandidate_t candidate;
} Daisy_AllocationEntry_t;

/*
 * At most 247 unique Modbus unicast candidates
 * can exist in this abstract table.
 *
 * This is not a physical Daisy Chain limit.
 */
#define DAISY_ALLOCATION_MAX_ENTRIES (247U)

/*
 * Table scope:
 * One synthetic logical chain and one address domain.
 *
 * Caller owns a readable array of at least count entries.
 * Table must remain immutable during each API call.
 * No heap allocation or persistent table storage.
 */
Daisy_Status_t Daisy_Allocation_Validate(
    const Daisy_AllocationEntry_t *entries,
    size_t count);

/*
 * Lookup validates the entire table before returning
 * a candidate. Production validity remains disabled.
 *
 * Output must not overlap the input table.
 */
Daisy_Status_t Daisy_Allocation_Lookup(
    const Daisy_AllocationEntry_t *entries,
    size_t count,
    uint16_t position,
    Daisy_ShelfType_t shelf_type,
    Daisy_AddressCandidate_t *candidate);

#ifdef __cplusplus
}
#endif

#endif
