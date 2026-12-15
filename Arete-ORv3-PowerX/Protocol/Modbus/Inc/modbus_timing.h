#ifndef ARETE_MODBUS_TIMING_H
#define ARETE_MODBUS_TIMING_H

#include "modbus_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MODBUS_RTU_FIXED_BAUD_THRESHOLD UINT32_C(19200)
#define MODBUS_RTU_FIXED_T15_US UINT32_C(750)
#define MODBUS_RTU_FIXED_T35_US UINT32_C(1750)

typedef struct
{
    uint32_t t15_us;
    uint32_t t35_us;

} Modbus_Timing_t;

typedef enum
{
    MODBUS_GAP_CONTIGUOUS = 0,
    MODBUS_GAP_INVALID,
    MODBUS_GAP_FRAME_BOUNDARY

} Modbus_Gap_t;

/*
 * Calculate RTU timing from actual UART character format.
 * parity_bits: 0 or 1.
 * stop_bits: 1 or 2.
 * Data bits must be 8.
 *
 * Format calculation does not certify product compliance.
 * Failure leaves timing unchanged.
 */
bool Modbus_Timing_Get(
    uint32_t baud_rate,
    uint8_t data_bits,
    uint8_t parity_bits,
    uint8_t stop_bits,
    Modbus_Timing_t *timing);

/*
 * Unsigned wrap-safe elapsed time.
 * The actual interval must be less than one timer period.
 */
uint32_t Modbus_Timing_ElapsedUs(
    uint32_t start_us,
    uint32_t now_us);

/*
 * Classify measured wire silence between characters.
 * Do not use main-loop processing timestamps.
 * Failure leaves gap unchanged.
 */
bool Modbus_Timing_ClassifyGap(
    const Modbus_Timing_t *timing,
    uint32_t silence_us,
    Modbus_Gap_t *gap);

#ifdef __cplusplus
}
#endif

#endif