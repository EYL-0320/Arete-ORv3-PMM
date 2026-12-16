#ifndef DAISY_IDENTITY_H
#define DAISY_IDENTITY_H

#include "daisy_types.h"

/*
 * Pure logic. No GPIO, UART or hardware access.
 * Inputs are already sampled logical values.
 */

Daisy_Status_t Daisy_Identity_DecodeShelfType(
    uint8_t raw_shelf_id,
    Daisy_ShelfType_t *shelf_type);

Daisy_NodeRole_t Daisy_Identity_DecodeNodeRole(
    bool a2_high);

Daisy_Status_t Daisy_Identity_Evaluate(
    uint8_t raw_shelf_id,
    bool a2_high,
    Daisy_Identity_t *identity);

#endif
