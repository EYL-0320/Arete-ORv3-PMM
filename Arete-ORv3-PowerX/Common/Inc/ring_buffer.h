#ifndef ARETE_RING_BUFFER_H
#define ARETE_RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Generic byte-oriented FIFO ring buffer.
 *
 * Storage is provided and owned by the caller.
 * All operations must execute in a single main context.
 *
 * This module is not thread-safe or ISR-safe.
 *
 * Public members are implementation state and must not
 * be modified directly by callers.
 *
 * Before using any API other than RingBuffer_Init(),
 * the object must be zero-initialized or successfully
 * initialized by RingBuffer_Init().
 *
 * Arbitrary uninitialized objects are not valid inputs
 * to APIs other than RingBuffer_Init().
 */
typedef struct
{
    uint8_t *storage;
    size_t capacity;
    size_t head;
    size_t tail;
    size_t count;
} RingBuffer_t;

/**
 * @brief Initialize an empty ring buffer.
 *
 * All nonzero capacities are supported.
 * The full advertised capacity is usable.
 *
 * Storage must remain valid throughout the buffer lifetime
 * and must not overlap the RingBuffer_t object.
 *
 * Invalid NULL or zero-capacity arguments return false
 * without changing rb.
 */
bool RingBuffer_Init(
    RingBuffer_t *rb,
    uint8_t *storage,
    size_t capacity);

/**
 * @brief Reset the buffer without erasing backing storage.
 *
 * Storage and capacity are preserved.
 * NULL or inactive objects are ignored.
 */
void RingBuffer_Reset(RingBuffer_t *rb);

/**
 * @brief Return total storage capacity in bytes.
 *
 * NULL or inactive objects return zero.
 */
size_t RingBuffer_GetCapacity(const RingBuffer_t *rb);

/**
 * @brief Return the number of readable bytes.
 *
 * NULL or inactive objects return zero.
 */
size_t RingBuffer_GetUsed(const RingBuffer_t *rb);

/**
 * @brief Return the number of writable bytes.
 *
 * NULL or inactive objects return zero.
 */
size_t RingBuffer_GetFree(const RingBuffer_t *rb);

/**
 * @brief Return true when a valid buffer is empty.
 *
 * NULL or inactive objects return false.
 */
bool RingBuffer_IsEmpty(const RingBuffer_t *rb);

/**
 * @brief Return true when a valid buffer is full.
 *
 * NULL or inactive objects return false.
 */
bool RingBuffer_IsFull(const RingBuffer_t *rb);

/**
 * @brief Append bytes without overwriting unread data.
 *
 * Partial writes are permitted.
 * Returns the actual number of bytes written.
 *
 * Source memory must not overlap internal storage or rb.
 * NULL arguments, inactive objects, and zero-length
 * requests return zero.
 */
size_t RingBuffer_Write(
    RingBuffer_t *rb,
    const uint8_t *src,
    size_t length);

/**
 * @brief Read and consume bytes in FIFO order.
 *
 * Partial reads are permitted.
 * Returns the actual number of bytes read.
 *
 * Destination memory must not overlap internal storage
 * or the RingBuffer_t object.
 *
 * NULL arguments, inactive objects, and zero-length
 * requests return zero.
 */
size_t RingBuffer_Read(
    RingBuffer_t *rb,
    uint8_t *dst,
    size_t length);

/**
 * @brief Copy readable bytes without consuming them.
 *
 * Reading starts at the current tail.
 * Returns the actual number of bytes copied.
 *
 * Destination memory must not overlap internal storage
 * or the RingBuffer_t object.
 *
 * NULL arguments, inactive objects, and zero-length
 * requests return zero.
 */
size_t RingBuffer_Peek(
    const RingBuffer_t *rb,
    uint8_t *dst,
    size_t length);

#ifdef __cplusplus
}
#endif

#endif /* ARETE_RING_BUFFER_H */
