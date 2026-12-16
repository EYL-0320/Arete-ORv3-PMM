#ifndef DAISY_ADDRESS_H
#define DAISY_ADDRESS_H

#include <stdbool.h>
#include <stdint.h>
#include "daisy_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Numeric constraints, not production allocation rules. */
#define DAISY_ADDRESS_MODBUS_MIN (1U)
#define DAISY_ADDRESS_MODBUS_MAX (247U)
#define DAISY_ADDRESS_BBU_MAX    (15U)

#define DAISY_ADDRESS_PRODUCTION_ENABLED (0U)

#if DAISY_ADDRESS_PRODUCTION_ENABLED != 0U
#error "Production address allocation is not authorized"
#endif

typedef struct
{
    Daisy_ShelfType_t shelf_type;
    uint8_t modbus_address;
    uint8_t bbu_address;
    bool has_bbu_address;
} Daisy_AddressCandidate_t;

typedef struct
{
    Daisy_AddressCandidate_t candidate;
    bool initialized;
    bool candidate_available;
} Daisy_AddressContext_t;

/* Main-context only. Init requires a fresh context. */
Daisy_Status_t Daisy_Address_Init(
    Daisy_AddressContext_t *context);

Daisy_Status_t Daisy_Address_SetCandidate(
    Daisy_AddressContext_t *context,
    const Daisy_AddressCandidate_t *candidate);

Daisy_Status_t Daisy_Address_GetCandidate(
    const Daisy_AddressContext_t *context,
    Daisy_AddressCandidate_t *candidate);

Daisy_Status_t Daisy_Address_Invalidate(
    Daisy_AddressContext_t *context);

/* Candidate availability never establishes production validity. */
bool Daisy_Address_IsValid(
    const Daisy_AddressContext_t *context);

#ifdef __cplusplus
}
#endif

#endif
