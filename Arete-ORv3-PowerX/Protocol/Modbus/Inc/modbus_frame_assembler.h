#ifndef ARETE_MODBUS_FRAME_ASSEMBLER_H
#define ARETE_MODBUS_FRAME_ASSEMBLER_H

#include "modbus_rtu.h"
#include "modbus_timing.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    Modbus_Timing_t timing;

    uint8_t active[MODBUS_RTU_MAX_ADU_SIZE];
    uint8_t ready[MODBUS_RTU_MAX_ADU_SIZE];

    size_t active_length;
    size_t ready_length;

    bool initialized;
    bool synchronized;
    bool dropping;
    bool fault;

} Modbus_FrameAssembler_t;

/*
 * Main-context only. No dynamic allocation.
 * Do not modify context members directly.
 *
 * Initialization requires a subsequent verified
 * t3.5 silence before accepting the first frame.
 */
bool Modbus_FrameAssembler_Init(
    Modbus_FrameAssembler_t *assembler,
    const Modbus_Timing_t *timing);

/*
 * silence_us is measured wire silence before this byte,
 * not elapsed time between main-loop processing calls.
 *
 * Each byte must be supplied exactly once in wire order.
 */
Modbus_Result_t Modbus_FrameAssembler_PushByte(
    Modbus_FrameAssembler_t *assembler,
    uint8_t byte,
    uint32_t silence_us);

/*
 * Caller certifies that all received bytes have already
 * been delivered and the wire has remained idle.
 */
Modbus_Result_t Modbus_FrameAssembler_NotifySilence(
    Modbus_FrameAssembler_t *assembler,
    uint32_t silence_us);

/*
 * Copy and consume one completed, CRC-valid frame.
 * Insufficient output capacity preserves the frame.
 */
Modbus_Result_t Modbus_FrameAssembler_Take(
    Modbus_FrameAssembler_t *assembler,
    uint8_t *output,
    size_t capacity,
    size_t *written);

/*
 * Invalidate pending data after transport data loss.
 * Explicit reinitialization is required after a fault.
 */
void Modbus_FrameAssembler_Invalidate(
    Modbus_FrameAssembler_t *assembler);

#ifdef __cplusplus
}
#endif

#endif