#include "ring_buffer.h"

#include <string.h>

/**
 * @brief Return the smaller of two sizes.
 */
static size_t RingBuffer_MinSize(size_t a, size_t b)
{
    return (a < b) ? a : b;
}

/**
 * @brief Validate the accessible ring buffer state.
 *
 * This does not validate arbitrary pointers or detect
 * invalid caller-owned memory ranges.
 */
static bool RingBuffer_IsValid(const RingBuffer_t *rb)
{
    if ((rb == NULL) ||
        (rb->storage == NULL) ||
        (rb->capacity == 0U))
    {
        return false;
    }

    if ((rb->head >= rb->capacity) ||
        (rb->tail >= rb->capacity) ||
        (rb->count > rb->capacity))
    {
        return false;
    }

    return true;
}

/**
 * @brief Advance an index without overflowing size_t.
 *
 * Preconditions:
 *   index < capacity
 *   length <= capacity
 *   capacity > 0
 */
static size_t RingBuffer_Advance(
    size_t index,
    size_t length,
    size_t capacity)
{
    const size_t remaining = capacity - index;

    if (length >= remaining)
    {
        return length - remaining;
    }

    return index + length;
}

bool RingBuffer_Init(
    RingBuffer_t *rb,
    uint8_t *storage,
    size_t capacity)
{
    if ((rb == NULL) ||
        (storage == NULL) ||
        (capacity == 0U))
    {
        return false;
    }

    rb->storage = storage;
    rb->capacity = capacity;
    rb->head = 0U;
    rb->tail = 0U;
    rb->count = 0U;

    return true;
}

void RingBuffer_Reset(RingBuffer_t *rb)
{
    if (!RingBuffer_IsValid(rb))
    {
        return;
    }

    rb->head = 0U;
    rb->tail = 0U;
    rb->count = 0U;
}

size_t RingBuffer_GetCapacity(const RingBuffer_t *rb)
{
    if (!RingBuffer_IsValid(rb))
    {
        return 0U;
    }

    return rb->capacity;
}

size_t RingBuffer_GetUsed(const RingBuffer_t *rb)
{
    if (!RingBuffer_IsValid(rb))
    {
        return 0U;
    }

    return rb->count;
}

size_t RingBuffer_GetFree(const RingBuffer_t *rb)
{
    if (!RingBuffer_IsValid(rb))
    {
        return 0U;
    }

    return rb->capacity - rb->count;
}

bool RingBuffer_IsEmpty(const RingBuffer_t *rb)
{
    return RingBuffer_IsValid(rb) &&
           (rb->count == 0U);
}

bool RingBuffer_IsFull(const RingBuffer_t *rb)
{
    return RingBuffer_IsValid(rb) &&
           (rb->count == rb->capacity);
}

size_t RingBuffer_Write(
    RingBuffer_t *rb,
    const uint8_t *src,
    size_t length)
{
    if (!RingBuffer_IsValid(rb) ||
        (src == NULL) ||
        (length == 0U))
    {
        return 0U;
    }

    const size_t free_size = rb->capacity - rb->count;

    const size_t write_size =
        RingBuffer_MinSize(length, free_size);

    if (write_size == 0U)
    {
        return 0U;
    }

    const size_t first_size = RingBuffer_MinSize(
        write_size,
        rb->capacity - rb->head);

    const size_t second_size = write_size - first_size;

    memcpy(
        &rb->storage[rb->head],
        src,
        first_size);

    if (second_size > 0U)
    {
        memcpy(
            rb->storage,
            &src[first_size],
            second_size);
    }

    rb->head = RingBuffer_Advance(
        rb->head,
        write_size,
        rb->capacity);

    rb->count += write_size;

    return write_size;
}

size_t RingBuffer_Peek(
    const RingBuffer_t *rb,
    uint8_t *dst,
    size_t length)
{
    if (!RingBuffer_IsValid(rb) ||
        (dst == NULL) ||
        (length == 0U))
    {
        return 0U;
    }

    const size_t read_size =
        RingBuffer_MinSize(length, rb->count);

    if (read_size == 0U)
    {
        return 0U;
    }

    const size_t first_size = RingBuffer_MinSize(
        read_size,
        rb->capacity - rb->tail);

    const size_t second_size = read_size - first_size;

    memcpy(
        dst,
        &rb->storage[rb->tail],
        first_size);

    if (second_size > 0U)
    {
        memcpy(
            &dst[first_size],
            rb->storage,
            second_size);
    }

    return read_size;
}

size_t RingBuffer_Read(
    RingBuffer_t *rb,
    uint8_t *dst,
    size_t length)
{
    const size_t read_size =
        RingBuffer_Peek(rb, dst, length);

    if (read_size == 0U)
    {
        return 0U;
    }

    rb->tail = RingBuffer_Advance(
        rb->tail,
        read_size,
        rb->capacity);

    rb->count -= read_size;

    return read_size;
}
