#include "modbus_frame_assembler.h"

#include <string.h>

static bool valid(
    const Modbus_FrameAssembler_t *assembler)
{
    return (assembler != NULL) &&
        assembler->initialized;
}

void Modbus_FrameAssembler_Invalidate(
    Modbus_FrameAssembler_t *assembler)
{
    if (valid(assembler))
    {
        assembler->active_length = 0U;
        assembler->ready_length = 0U;
        assembler->synchronized = false;
        assembler->dropping = true;
        assembler->fault = true;
    }
}

bool Modbus_FrameAssembler_Init(
    Modbus_FrameAssembler_t *assembler,
    const Modbus_Timing_t *timing)
{
    if ((assembler == NULL) ||
        (timing == NULL) ||
        (timing->t15_us == 0U) ||
        (timing->t35_us <= timing->t15_us))
    {
        return false;
    }

    const Modbus_Timing_t copy = *timing;

    memset(assembler, 0, sizeof(*assembler));

    assembler->timing = copy;
    assembler->initialized = true;

    return true;
}

static Modbus_Result_t finish(
    Modbus_FrameAssembler_t *assembler)
{
    const size_t length = assembler->active_length;

    assembler->active_length = 0U;

    if (assembler->dropping)
    {
        assembler->dropping = false;
        return MODBUS_NO_DATA;
    }

    if (length == 0U)
    {
        return MODBUS_NO_DATA;
    }

    Modbus_RTU_FrameView_t view;

    const Modbus_Result_t result =
        Modbus_RTU_Decode(
            assembler->active,
            length,
            &view);

    if (result != MODBUS_OK)
    {
        return result;
    }

    if (assembler->ready_length != 0U)
    {
        Modbus_FrameAssembler_Invalidate(assembler);
        return MODBUS_NO_SPACE;
    }

    memcpy(
        assembler->ready,
        assembler->active,
        length);

    assembler->ready_length = length;

    return MODBUS_OK;
}

Modbus_Result_t Modbus_FrameAssembler_NotifySilence(
    Modbus_FrameAssembler_t *assembler,
    uint32_t silence_us)
{
    if (!valid(assembler))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (assembler->fault)
    {
        return MODBUS_TRANSPORT_ERROR;
    }

    if (silence_us < assembler->timing.t35_us)
    {
        return MODBUS_NO_DATA;
    }

    assembler->synchronized = true;

    return finish(assembler);
}

Modbus_Result_t Modbus_FrameAssembler_PushByte(
    Modbus_FrameAssembler_t *assembler,
    uint8_t byte,
    uint32_t silence_us)
{
    if (!valid(assembler))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (assembler->fault)
    {
        return MODBUS_TRANSPORT_ERROR;
    }

    Modbus_Gap_t gap;

    if (!Modbus_Timing_ClassifyGap(
            &assembler->timing,
            silence_us,
            &gap))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    Modbus_Result_t previous = MODBUS_OK;

    if (gap == MODBUS_GAP_FRAME_BOUNDARY)
    {
        previous =
            Modbus_FrameAssembler_NotifySilence(
                assembler,
                silence_us);

        if (assembler->fault)
        {
            return previous;
        }
    }

    if (!assembler->synchronized)
    {
        return MODBUS_NO_DATA;
    }

    if ((gap == MODBUS_GAP_INVALID) &&
        (assembler->active_length != 0U))
    {
        assembler->active_length = 0U;
        assembler->dropping = true;

        return MODBUS_INVALID_LENGTH;
    }

    if (assembler->dropping)
    {
        return MODBUS_NO_DATA;
    }

    if (assembler->active_length >=
        MODBUS_RTU_MAX_ADU_SIZE)
    {
        assembler->active_length = 0U;
        assembler->dropping = true;

        return MODBUS_NO_SPACE;
    }

    assembler->active[
        assembler->active_length] = byte;

    assembler->active_length++;

    if (previous == MODBUS_NO_DATA)
    {
        return MODBUS_OK;
    }

    return previous;
}

Modbus_Result_t Modbus_FrameAssembler_Take(
    Modbus_FrameAssembler_t *assembler,
    uint8_t *output,
    size_t capacity,
    size_t *written)
{
    if (!valid(assembler) ||
        (output == NULL) ||
        (written == NULL))
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (assembler->fault)
    {
        return MODBUS_TRANSPORT_ERROR;
    }

    if (assembler->ready_length == 0U)
    {
        return MODBUS_NO_DATA;
    }

    if (capacity < assembler->ready_length)
    {
        return MODBUS_NO_SPACE;
    }

    memcpy(
        output,
        assembler->ready,
        assembler->ready_length);

    *written = assembler->ready_length;
    assembler->ready_length = 0U;

    return MODBUS_OK;
}