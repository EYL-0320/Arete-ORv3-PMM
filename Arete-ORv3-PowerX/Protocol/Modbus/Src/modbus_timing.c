#include "modbus_timing.h"

bool Modbus_Timing_Get(
    uint32_t baud_rate,
    uint8_t data_bits,
    uint8_t parity_bits,
    uint8_t stop_bits,
    Modbus_Timing_t *timing)
{
    if ((timing == NULL) ||
        (baud_rate == 0U) ||
        (data_bits != 8U) ||
        (parity_bits > 1U) ||
        ((stop_bits != 1U) && (stop_bits != 2U)))
    {
        return false;
    }

    Modbus_Timing_t result;

    if (baud_rate > MODBUS_RTU_FIXED_BAUD_THRESHOLD)
    {
        result.t15_us = MODBUS_RTU_FIXED_T15_US;
        result.t35_us = MODBUS_RTU_FIXED_T35_US;
    }
    else
    {
        const uint64_t bits =
            UINT64_C(1) +
            (uint64_t)data_bits +
            (uint64_t)parity_bits +
            (uint64_t)stop_bits;

        const uint64_t baud = (uint64_t)baud_rate;

        const uint64_t t15 =
            (bits * UINT64_C(1500000) + baud - 1U) /
            baud;

        const uint64_t t35 =
            (bits * UINT64_C(3500000) + baud - 1U) /
            baud;

        if ((t15 == 0U) ||
            (t35 > UINT32_MAX) ||
            (t15 >= t35))
        {
            return false;
        }

        result.t15_us = (uint32_t)t15;
        result.t35_us = (uint32_t)t35;
    }

    *timing = result;
    return true;
}

uint32_t Modbus_Timing_ElapsedUs(
    uint32_t start_us,
    uint32_t now_us)
{
    return now_us - start_us;
}

bool Modbus_Timing_ClassifyGap(
    const Modbus_Timing_t *timing,
    uint32_t silence_us,
    Modbus_Gap_t *gap)
{
    if ((timing == NULL) ||
        (gap == NULL) ||
        (timing->t15_us == 0U) ||
        (timing->t35_us <= timing->t15_us))
    {
        return false;
    }

    Modbus_Gap_t result;

    if (silence_us >= timing->t35_us)
    {
        result = MODBUS_GAP_FRAME_BOUNDARY;
    }
    else if (silence_us > timing->t15_us)
    {
        result = MODBUS_GAP_INVALID;
    }
    else
    {
        result = MODBUS_GAP_CONTIGUOUS;
    }

    *gap = result;
    return true;
}