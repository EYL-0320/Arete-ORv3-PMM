#include "uart_transport.h"
#include "uart_transport_config.h"
#include "ring_buffer.h"
#include "uart_transport_hw.h"
#include "uart_transport_timeout.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * Phase 02B-09 event-driven transport core.
 *
 * Main-context scheduling and event consumption.
 * Callbacks publish metadata through the BSP event queue.
 *
 * Faulted buffers remain quarantined until a later
 * recovery implementation establishes hardware quiescence.
 */

typedef struct
{
    uint8_t *rx_storage;
    uint8_t *tx_storage;
    uint8_t *rx_staging;
    uint8_t *tx_staging;
} TransportBuffers_t;

typedef struct
{
    UART_Transport_PortConfig_t config;
    UART_Transport_Status_t status;
    UART_Transport_Statistics_t stats;

    RingBuffer_t rx_ring;
    RingBuffer_t tx_ring;

    uint8_t *rx_staging;
    uint8_t *tx_staging;

    size_t frame_lengths[UART_TRANSPORT_TX_FRAME_QUEUE_DEPTH];
    size_t frame_head;
    size_t frame_tail;
    size_t frame_count;

    UART_Transport_Deadline_t tx_deadline;
    UART_Transport_Deadline_t rx_abort_deadline;
    UART_Transport_Deadline_t tx_abort_deadline;

    bool rx_abort_confirmed;
    bool tx_abort_confirmed;
    bool tx_timeout_pending;

    bool fault_shutdown_started;
    bool fault_shutdown_complete;
    bool fault_shutdown_failed;
    bool fault_quarantined;
    bool fault_rx_abort_inflight;
    bool fault_tx_abort_inflight;

    UART_Transport_Deadline_t fault_deadline;
    size_t active_tx_length;

    UART_Transport_TxTokenTracker_t tx_tracker;
    bool tracked_tx_active;
    uint32_t observed_event_drops;

    bool running;
    bool stop_requested;
    bool rx_owned;
    bool tx_owned;

} TransportPort_t;

#define ALIGNED_BUFFER(name, capacity) \
    _Alignas(UART_TRANSPORT_DMA_ALIGNMENT) \
    static uint8_t name[capacity]

ALIGNED_BUFFER(up_rx, UART_TRANSPORT_UPSTREAM_RX_RING_SIZE);
ALIGNED_BUFFER(up_tx, UART_TRANSPORT_UPSTREAM_TX_RING_SIZE);
ALIGNED_BUFFER(up_rs, UART_TRANSPORT_UPSTREAM_RX_STAGING_SIZE);
ALIGNED_BUFFER(up_ts, UART_TRANSPORT_UPSTREAM_TX_STAGING_SIZE);

ALIGNED_BUFFER(down_rx, UART_TRANSPORT_DOWNSTREAM_RX_RING_SIZE);
ALIGNED_BUFFER(down_tx, UART_TRANSPORT_DOWNSTREAM_TX_RING_SIZE);
ALIGNED_BUFFER(down_rs, UART_TRANSPORT_DOWNSTREAM_RX_STAGING_SIZE);
ALIGNED_BUFFER(down_ts, UART_TRANSPORT_DOWNSTREAM_TX_STAGING_SIZE);

ALIGNED_BUFFER(daisy_rx, UART_TRANSPORT_DAISY_RX_RING_SIZE);
ALIGNED_BUFFER(daisy_tx, UART_TRANSPORT_DAISY_TX_RING_SIZE);
ALIGNED_BUFFER(daisy_rs, UART_TRANSPORT_DAISY_RX_STAGING_SIZE);
ALIGNED_BUFFER(daisy_ts, UART_TRANSPORT_DAISY_TX_STAGING_SIZE);

static const TransportBuffers_t buffers[] =
{
    {up_rx, up_tx, up_rs, up_ts},
    {down_rx, down_tx, down_rs, down_ts},
    {daisy_rx, daisy_tx, daisy_rs, daisy_ts}
};

_Static_assert(UART_TRANSPORT_PORT_COUNT == 3,
               "Unexpected port count");

_Static_assert(UART_TRANSPORT_TOTAL_PAYLOAD_BYTES == 6400U,
               "Unexpected payload size");

_Static_assert(UART_TRANSPORT_TX_FRAME_QUEUE_DEPTH > 0U,
               "Invalid frame queue depth");

static TransportPort_t ports[UART_TRANSPORT_PORT_COUNT];
static bool initialized;

static bool valid_port(UART_Transport_Port_t port)
{
    return (unsigned int)port <
           (unsigned int)UART_TRANSPORT_PORT_COUNT;
}

static UART_Transport_Result_t check_port(
    UART_Transport_Port_t port)
{
    if (!valid_port(port))
    {
        return UART_TRANSPORT_INVALID_PORT;
    }

    if (!initialized)
    {
        return UART_TRANSPORT_NOT_INITIALIZED;
    }

    return UART_TRANSPORT_OK;
}

static UART_Transport_Result_t record(
    TransportPort_t *p,
    UART_Transport_Result_t result)
{
    p->status.last_result = result;
    return result;
}

static void add_counter(uint32_t *counter, size_t amount)
{
    if (amount > (UINT32_MAX - *counter))
    {
        *counter = UINT32_MAX;
    }
    else
    {
        *counter += (uint32_t)amount;
    }
}

static UART_Transport_Result_t reject_tx(
    TransportPort_t *p,
    UART_Transport_Result_t result)
{
    add_counter(&p->stats.tx_rejected_requests, 1U);
    return record(p, result);
}

static void fail_tracked_tx(TransportPort_t *p)
{
    if (p->tx_tracker.current.state ==
        UART_TRANSPORT_TX_TOKEN_PENDING)
    {
        (void)UART_Transport_TxToken_Fail(
            &p->tx_tracker,
            p->tx_tracker.current.token,
            UART_Transport_HW_GetTimeUs());
    }
}

static void discard_tx_queue(TransportPort_t *p)
{
    fail_tracked_tx(p);
    add_counter(&p->stats.tx_discarded_bytes,
                RingBuffer_GetUsed(&p->tx_ring));

    RingBuffer_Reset(&p->tx_ring);

    memset(p->frame_lengths, 0,
           sizeof(p->frame_lengths));

    p->frame_head = 0U;
    p->frame_tail = 0U;
    p->frame_count = 0U;
}

static void enter_fault(
    TransportPort_t *p,
    UART_Transport_ErrorFlags_t flags,
    UART_Transport_Result_t result);

static UART_Transport_Result_t enqueue_tx(
    TransportPort_t *p,
    const uint8_t *data,
    size_t length)
{
    if ((p->frame_count >= p->config.tx_frame_queue_depth) ||
        (RingBuffer_GetFree(&p->tx_ring) < length))
    {
        return reject_tx(p, UART_TRANSPORT_NO_SPACE);
    }

    /*
     * Main-context only. The capacity check and write are
     * indivisible with respect to other transport operations.
     */
    if (RingBuffer_Write(&p->tx_ring, data, length) != length)
    {
        enter_fault(
            p,
            UART_TRANSPORT_ERROR_INTERNAL,
            UART_TRANSPORT_INTERNAL_ERROR);

        return reject_tx(p, UART_TRANSPORT_INTERNAL_ERROR);
    }

    p->frame_lengths[p->frame_head] = length;

    p->frame_head =
        (p->frame_head + 1U) % p->config.tx_frame_queue_depth;

    ++p->frame_count;

    add_counter(&p->stats.tx_accepted_bytes, length);

    return record(p, UART_TRANSPORT_OK);
}

static void enter_fault(
    TransportPort_t *p,
    UART_Transport_ErrorFlags_t flags,
    UART_Transport_Result_t result)
{
    if (p->status.rx_state != UART_TRANSPORT_RX_FAULT &&
        p->status.tx_state != UART_TRANSPORT_TX_FAULT)
    {
        p->fault_rx_abort_inflight =
            p->status.rx_state == UART_TRANSPORT_RX_ABORTING;

        p->fault_tx_abort_inflight =
            p->status.tx_state == UART_TRANSPORT_TX_ABORTING;
    }

    if (p->rx_owned || p->tx_owned ||
        ((flags & (UART_TRANSPORT_ERROR_EVENT_LOSS |
                   UART_TRANSPORT_ERROR_INVALID_EVENT |
                   UART_TRANSPORT_ERROR_ABORT_FAILED |
                   UART_TRANSPORT_ERROR_START_FAILED)) != 0U))
    {
        p->fault_quarantined = true;
    }

    p->status.error_flags |= flags;

    p->status.rx_state = UART_TRANSPORT_RX_FAULT;
    p->status.tx_state = UART_TRANSPORT_TX_FAULT;

    p->running = false;

    UART_Transport_Deadline_Stop(&p->tx_deadline);
    UART_Transport_Deadline_Stop(&p->rx_abort_deadline);
    UART_Transport_Deadline_Stop(&p->tx_abort_deadline);

    /*
     * Do not release or overwrite staging buffers.
     * Active ownership remains quarantined.
     */
    discard_tx_queue(p);

    (void)record(p, result);
}

/*
 * Abort requests are asynchronous.
 * Establish state before calling the hardware adapter.
 */
static UART_Transport_Result_t abort_failed(
    TransportPort_t *p,
    UART_Transport_Result_t result)
{
    add_counter(&p->stats.abort_failures, 1U);

    enter_fault(
        p,
        UART_TRANSPORT_ERROR_ABORT_FAILED,
        result);

    return result;
}

static UART_Transport_Result_t request_rx_abort(
    TransportPort_t *p)
{
    if (!p->rx_owned)
    {
        return UART_TRANSPORT_OK;
    }

    if (p->status.rx_state == UART_TRANSPORT_RX_ABORTING)
    {
        return UART_TRANSPORT_OK;
    }

    if (p->status.rx_state != UART_TRANSPORT_RX_ARMED)
    {
        return UART_TRANSPORT_INVALID_STATE;
    }

    p->rx_abort_confirmed = false;
    p->status.rx_state = UART_TRANSPORT_RX_ABORTING;

    if (!UART_Transport_Deadline_Start(
            &p->rx_abort_deadline,
            UART_Transport_HW_GetTimeUs(),
            UART_TRANSPORT_ABORT_TIMEOUT_US))
    {
        return abort_failed(
            p, UART_TRANSPORT_INTERNAL_ERROR);
    }

    const UART_Transport_Result_t result =
        UART_Transport_HW_AbortRx(p->status.port);

    if (result != UART_TRANSPORT_OK)
    {
        return abort_failed(p, result);
    }

    return UART_TRANSPORT_OK;
}

static UART_Transport_Result_t request_tx_abort(
    TransportPort_t *p)
{
    if (!p->tx_owned)
    {
        return UART_TRANSPORT_OK;
    }

    if (p->status.tx_state == UART_TRANSPORT_TX_ABORTING)
    {
        return UART_TRANSPORT_OK;
    }

    if (p->status.tx_state != UART_TRANSPORT_TX_ACTIVE)
    {
        return UART_TRANSPORT_INVALID_STATE;
    }

    UART_Transport_Deadline_Stop(&p->tx_deadline);

    p->tx_abort_confirmed = false;
    p->status.tx_state = UART_TRANSPORT_TX_ABORTING;

    if (!UART_Transport_Deadline_Start(
            &p->tx_abort_deadline,
            UART_Transport_HW_GetTimeUs(),
            UART_TRANSPORT_ABORT_TIMEOUT_US))
    {
        return abort_failed(
            p, UART_TRANSPORT_INTERNAL_ERROR);
    }

    const UART_Transport_Result_t result =
        UART_Transport_HW_AbortTx(p->status.port);

    if (result != UART_TRANSPORT_OK)
    {
        return abort_failed(p, result);
    }

    return UART_TRANSPORT_OK;
}

static void invalid_event(TransportPort_t *p)
{
    add_counter(&p->stats.invalid_events, 1U);

    enter_fault(
        p,
        UART_TRANSPORT_ERROR_INVALID_EVENT,
        UART_TRANSPORT_HARDWARE_ERROR);
}

static bool check_event_queue(TransportPort_t *p)
{
    UART_Transport_HW_EventStatus_t status;

    if (!UART_Transport_HW_GetEventStatus(
            p->status.port, &status))
    {
        enter_fault(
            p,
            UART_TRANSPORT_ERROR_INTERNAL,
            UART_TRANSPORT_INTERNAL_ERROR);

        return false;
    }

    if (status.dropped > p->observed_event_drops)
    {
        add_counter(
            &p->stats.lost_events,
            (size_t)(status.dropped -
                     p->observed_event_drops));
    }

    p->observed_event_drops = status.dropped;

    if (status.overflow)
    {
        enter_fault(
            p,
            UART_TRANSPORT_ERROR_EVENT_LOSS,
            UART_TRANSPORT_HARDWARE_ERROR);

        return false;
    }

    return true;
}

static UART_Transport_Result_t arm_rx(
    TransportPort_t *p)
{
    if (p->rx_owned ||
        (p->config.rs485 && p->tx_owned))
    {
        return UART_TRANSPORT_BUSY;
    }

    if (!UART_Transport_HW_CheckRxBarrier(p->status.port))
    {
        return UART_TRANSPORT_BUSY;
    }

    p->rx_owned = true;
    p->status.rx_state = UART_TRANSPORT_RX_ARMED;

    UART_Transport_Result_t result =
        UART_Transport_HW_StartRx(
            p->status.port,
            p->rx_staging,
            p->config.rx_staging_size);

    if (result != UART_TRANSPORT_OK)
    {
        /*
         * A failed asynchronous start is not assumed
         * to prove that hardware is quiescent.
         */
        add_counter(&p->stats.rx_rearm_failures, 1U);

        enter_fault(
            p,
            UART_TRANSPORT_ERROR_START_FAILED,
            result);
    }

    return result;
}

static void consume_rx(
    TransportPort_t *p,
    const UART_Transport_Event_t *event)
{
    const size_t length = (size_t)event->rx_size;

    if (!p->rx_owned ||
        (p->status.rx_state != UART_TRANSPORT_RX_ARMED) ||
        (length == 0U) ||
        (length > p->config.rx_staging_size))
    {
        invalid_event(p);
        return;
    }

    if (event->type == UART_TRANSPORT_EVENT_RX_HT)
    {
        if (p->config.rx_mode != UART_TRANSPORT_MODE_DMA)
        {
            invalid_event(p);
            return;
        }

        add_counter(&p->stats.rx_half_events, 1U);
        return;
    }

    if (event->type == UART_TRANSPORT_EVENT_RX_TC)
    {
        if (length != p->config.rx_staging_size)
        {
            invalid_event(p);
            return;
        }

        add_counter(&p->stats.rx_complete_events, 1U);
    }
    else
    {
        add_counter(&p->stats.rx_idle_events, 1U);
    }

    p->status.rx_state =
        UART_TRANSPORT_RX_DATA_PENDING;

    add_counter(&p->stats.rx_received_bytes, length);

    const size_t written = RingBuffer_Write(
        &p->rx_ring,
        p->rx_staging,
        length);

    add_counter(&p->stats.rx_enqueued_bytes, written);

    /*
     * Normal-mode IDLE/TC is the terminal RX event.
     * HT never reaches this release path.
     */
    p->rx_owned = false;
    p->status.rx_state = UART_TRANSPORT_RX_STOPPED;

    if (written != length)
    {
        add_counter(
            &p->stats.rx_dropped_bytes,
            length - written);

        add_counter(
            &p->stats.rx_overflow_events,
            1U);

        enter_fault(
            p,
            UART_TRANSPORT_ERROR_RX_OVERFLOW,
            UART_TRANSPORT_NO_SPACE);
    }
}

static void consume_error(
    TransportPort_t *p,
    uint32_t raw_error)
{
    UART_Transport_ErrorFlags_t flags =
        UART_Transport_HW_MapError(raw_error);

    if (flags == UART_TRANSPORT_ERROR_NONE)
    {
        flags = UART_TRANSPORT_ERROR_UNKNOWN_HW;
    }

    if ((flags & UART_TRANSPORT_ERROR_PARITY) != 0U)
    {
        add_counter(&p->stats.parity_errors, 1U);
    }

    if ((flags & UART_TRANSPORT_ERROR_FRAMING) != 0U)
    {
        add_counter(&p->stats.framing_errors, 1U);
    }

    if ((flags & UART_TRANSPORT_ERROR_NOISE) != 0U)
    {
        add_counter(&p->stats.noise_errors, 1U);
    }

    if ((flags & UART_TRANSPORT_ERROR_OVERRUN) != 0U)
    {
        add_counter(&p->stats.overrun_errors, 1U);
    }

    if ((flags & UART_TRANSPORT_ERROR_DMA) != 0U)
    {
        add_counter(&p->stats.dma_errors, 1U);
    }

    if ((flags & UART_TRANSPORT_ERROR_UNKNOWN_HW) != 0U)
    {
        add_counter(
            &p->stats.unknown_hardware_errors,
            1U);
    }

    enter_fault(
        p,
        flags,
        UART_TRANSPORT_HARDWARE_ERROR);
}

static void consume_event(
    TransportPort_t *p,
    const UART_Transport_Event_t *event)
{
    if (event->type == UART_TRANSPORT_EVENT_ERROR)
    {
        consume_error(p, event->raw_error);
        return;
    }

    if ((p->status.rx_state == UART_TRANSPORT_RX_FAULT) ||
        (p->status.tx_state == UART_TRANSPORT_TX_FAULT))
    {
        /*
         * Do not use late events to release quarantined
         * staging buffers.
         */
        return;
    }

    switch (event->type)
    {
        case UART_TRANSPORT_EVENT_RX_IDLE:
        case UART_TRANSPORT_EVENT_RX_TC:
        case UART_TRANSPORT_EVENT_RX_HT:
            /*
             * A natural RX event may race an abort.
             * Do not consume or release aborted staging.
             */
            if (p->status.rx_state !=
                UART_TRANSPORT_RX_ABORTING)
            {
                consume_rx(p, event);
            }
            break;

        case UART_TRANSPORT_EVENT_TX_COMPLETE:
            /*
             * Once abort is requested, completion is
             * resolved by the abort confirmation path.
             */
            if (p->status.tx_state ==
                UART_TRANSPORT_TX_ABORTING)
            {
                break;
            }

            if (!p->tx_owned ||
                (p->active_tx_length == 0U) ||
                (p->status.tx_state !=
                 UART_TRANSPORT_TX_ACTIVE))
            {
                invalid_event(p);
                break;
            }

            if (p->tracked_tx_active)
            {
                /*
                 * Reject a callback timestamp outside
                 * the active operation deadline window.
                 * Timestamp is publication time, not
                 * independent hardware provenance.
                 */
                if (!p->tx_deadline.active ||
                    ((uint32_t)(event->timestamp_us -
                                p->tx_deadline.start_us) >=
                     p->tx_deadline.duration_us))
                {
                    fail_tracked_tx(p);

                    enter_fault(
                        p,
                        UART_TRANSPORT_ERROR_TX_TIMEOUT,
                        UART_TRANSPORT_TIMEOUT);

                    break;
                }

                if (!UART_Transport_TxToken_Complete(
                        &p->tx_tracker,
                        p->tx_tracker.current.token,
                        event->timestamp_us))
                {
                    invalid_event(p);
                    break;
                }
            }

            p->tracked_tx_active = false;

            add_counter(
                &p->stats.tx_completed_bytes,
                p->active_tx_length);

            add_counter(
                &p->stats.tx_completed_operations,
                1U);

            UART_Transport_Deadline_Stop(&p->tx_deadline);

            p->active_tx_length = 0U;
            p->tx_owned = false;

            p->status.tx_state =
                p->stop_requested ?
                UART_TRANSPORT_TX_STOPPED :
                UART_TRANSPORT_TX_IDLE;

            break;

        case UART_TRANSPORT_EVENT_RX_ABORT_COMPLETE:
            if (!p->rx_owned ||
                p->rx_abort_confirmed ||
                (p->status.rx_state !=
                 UART_TRANSPORT_RX_ABORTING))
            {
                invalid_event(p);
                break;
            }

            p->rx_abort_confirmed = true;
            break;

        case UART_TRANSPORT_EVENT_TX_ABORT_COMPLETE:
            if (!p->tx_owned ||
                p->tx_abort_confirmed ||
                (p->status.tx_state !=
                 UART_TRANSPORT_TX_ABORTING))
            {
                invalid_event(p);
                break;
            }

            p->tx_abort_confirmed = true;
            break;

        case UART_TRANSPORT_EVENT_RX_UNKNOWN:
        default:
            invalid_event(p);
            break;
    }
}

static void schedule_tx(TransportPort_t *p)
{
    if (!p->running ||
        p->stop_requested ||
        p->tx_owned ||
        (p->status.tx_state != UART_TRANSPORT_TX_IDLE) ||
        (p->frame_count == 0U))
    {
        return;
    }

    /*
     * RS485 must finish RX abort before starting TX.
     * Daisy-chain RX remains independent.
     */
    if (p->config.rs485 && p->rx_owned)
    {
        (void)request_rx_abort(p);
        return;
    }

    /*
     * Check eligibility before removing a queued frame
     * or writing to the TX staging buffer.
     */
    if (!UART_Transport_HW_CheckTxBarrier(p->status.port))
    {
        return;
    }

    const size_t length =
        p->frame_lengths[p->frame_tail];

    if ((length == 0U) ||
        (length > p->config.tx_staging_size) ||
        (RingBuffer_GetUsed(&p->tx_ring) < length))
    {
        enter_fault(
            p,
            UART_TRANSPORT_ERROR_INTERNAL,
            UART_TRANSPORT_INTERNAL_ERROR);

        return;
    }

    uint32_t timeout_us;

    if (!UART_Transport_Timeout_GetTxUs(
            p->status.port, length, &timeout_us))
    {
        enter_fault(
            p,
            UART_TRANSPORT_ERROR_INTERNAL,
            UART_TRANSPORT_INTERNAL_ERROR);

        return;
    }

    if (RingBuffer_Read(
            &p->tx_ring,
            p->tx_staging,
            length) != length)
    {
        enter_fault(
            p,
            UART_TRANSPORT_ERROR_INTERNAL,
            UART_TRANSPORT_INTERNAL_ERROR);

        return;
    }

    p->frame_lengths[p->frame_tail] = 0U;

    p->frame_tail =
        (p->frame_tail + 1U) %
        p->config.tx_frame_queue_depth;

    p->frame_count--;

    /*
     * Establish ownership before the HAL request.
     * A callback may occur before the request returns.
     */
    p->active_tx_length = length;
    p->tx_owned = true;

    p->tracked_tx_active =
        p->tx_tracker.current.state ==
        UART_TRANSPORT_TX_TOKEN_PENDING;

    p->status.tx_state = UART_TRANSPORT_TX_ACTIVE;

    if (!UART_Transport_Deadline_Start(
            &p->tx_deadline,
            UART_Transport_HW_GetTimeUs(),
            timeout_us))
    {
        enter_fault(
            p,
            UART_TRANSPORT_ERROR_INTERNAL,
            UART_TRANSPORT_INTERNAL_ERROR);

        return;
    }

    UART_Transport_Result_t result =
        UART_Transport_HW_StartTx(
            p->status.port,
            p->tx_staging,
            length);

    if (result != UART_TRANSPORT_OK)
    {
        add_counter(&p->stats.tx_start_failures, 1U);

        enter_fault(
            p,
            UART_TRANSPORT_ERROR_START_FAILED,
            result);

        return;
    }

    add_counter(
        &p->stats.tx_started_operations,
        1U);
}

/*
 * TX timeout is fail-closed.
 *
 * Active staging remains quarantined.
 * Asynchronous abort completion and recovery are
 * integrated in the following state-machine batch.
 */
/*
 * Called only from the main context.
 * Completion events alone do not release ownership.
 */
static void service_abort(
    TransportPort_t *p,
    bool events_drained)
{
    const bool rx_aborting =
        p->status.rx_state ==
        UART_TRANSPORT_RX_ABORTING;

    const bool tx_aborting =
        p->status.tx_state ==
        UART_TRANSPORT_TX_ABORTING;

    if (!rx_aborting && !tx_aborting)
    {
        return;
    }

    const uint32_t now =
        UART_Transport_HW_GetTimeUs();

    UART_Transport_HW_Quiescence_t quiet =
        {false, false, false};

    const bool snapshot_valid =
        events_drained &&
        UART_Transport_HW_GetQuiescence(
            p->status.port, &quiet);

    if (rx_aborting &&
        p->rx_abort_confirmed &&
        snapshot_valid &&
        quiet.rx_quiet &&
        UART_Transport_HW_CheckIrqIdle(p->status.port))
    {
        UART_Transport_Deadline_Stop(
            &p->rx_abort_deadline);

        p->rx_abort_confirmed = false;
        p->rx_owned = false;

        p->status.rx_state =
            UART_TRANSPORT_RX_STOPPED;
    }

    if (tx_aborting &&
        p->tx_abort_confirmed &&
        snapshot_valid &&
        quiet.tx_quiet &&
        UART_Transport_HW_CheckTxBarrier(p->status.port))
    {
        UART_Transport_Deadline_Stop(
            &p->tx_abort_deadline);

        add_counter(
            &p->stats.tx_discarded_bytes,
            p->active_tx_length);

        add_counter(
            &p->stats.tx_aborted_operations,
            1U);

        fail_tracked_tx(p);
        p->tracked_tx_active = false;

        p->active_tx_length = 0U;
        p->tx_abort_confirmed = false;
        p->tx_owned = false;

        p->status.tx_state =
            p->stop_requested ?
            UART_TRANSPORT_TX_STOPPED :
            UART_TRANSPORT_TX_IDLE;

        if (p->tx_timeout_pending)
        {
            p->tx_timeout_pending = false;

            enter_fault(
                p,
                UART_TRANSPORT_ERROR_TX_TIMEOUT,
                UART_TRANSPORT_TIMEOUT);

            return;
        }

        (void)record(
            p, UART_TRANSPORT_ABORTED);
    }

    if (UART_Transport_Deadline_IsExpired(
            &p->rx_abort_deadline, now))
    {
        add_counter(&p->stats.rx_timeouts, 1U);

        (void)abort_failed(
            p, UART_TRANSPORT_TIMEOUT);

        return;
    }

    if (UART_Transport_Deadline_IsExpired(
            &p->tx_abort_deadline, now))
    {
        (void)abort_failed(
            p, UART_TRANSPORT_TIMEOUT);
    }
}

/*
 * TX timeout requests an abort and prevents new work.
 * A successful abort does not clear the timeout fault.
 */
static void service_tx_deadline(TransportPort_t *p)
{
    if (!p->tx_owned ||
        (p->status.tx_state != UART_TRANSPORT_TX_ACTIVE))
    {
        return;
    }

    if (!UART_Transport_Deadline_IsExpired(
            &p->tx_deadline,
            UART_Transport_HW_GetTimeUs()))
    {
        return;
    }

    add_counter(&p->stats.tx_timeouts, 1U);

    p->tx_timeout_pending = true;
    p->running = false;

    p->status.error_flags |=
        UART_TRANSPORT_ERROR_TX_TIMEOUT;

    discard_tx_queue(p);

    (void)record(
        p, UART_TRANSPORT_TIMEOUT);

    (void)request_tx_abort(p);
}

/*
 * Fault shutdown never depends on the event FIFO.
 * A lost callback cannot release quarantined staging.
 * No blocking HAL operation is permitted here.
 */
static void fault_shutdown_failed(TransportPort_t *p)
{
    if (!p->fault_shutdown_failed)
    {
        add_counter(&p->stats.abort_failures, 1U);
    }

    p->fault_shutdown_failed = true;
    p->fault_quarantined = true;

    p->status.error_flags |=
        UART_TRANSPORT_ERROR_ABORT_FAILED;

    UART_Transport_Deadline_Stop(&p->fault_deadline);
}

static void service_fault_shutdown(TransportPort_t *p)
{
    UART_Transport_HW_Quiescence_t quiet;

    if (p->fault_shutdown_failed ||
        p->fault_shutdown_complete)
    {
        return;
    }

    if (!p->fault_shutdown_started)
    {
        p->fault_shutdown_started = true;
        p->running = false;

        if (!UART_Transport_Deadline_Start(
                &p->fault_deadline,
                UART_Transport_HW_GetTimeUs(),
                UART_TRANSPORT_ABORT_TIMEOUT_US))
        {
            fault_shutdown_failed(p);
            return;
        }

        if (!UART_Transport_HW_GetQuiescence(
                p->status.port, &quiet))
        {
            fault_shutdown_failed(p);
            return;
        }

        /*
         * Do not issue another abort while an earlier
         * asynchronous abort may still be outstanding.
         */
        bool failed = false;

        if (!quiet.rx_quiet)
        {
            p->fault_quarantined = true;

            if (!p->fault_rx_abort_inflight)
            {
                p->fault_rx_abort_inflight = true;

                if (UART_Transport_HW_AbortRx(
                        p->status.port) != UART_TRANSPORT_OK)
                {
                    failed = true;
                }
            }
        }

        if (!quiet.tx_quiet)
        {
            p->fault_quarantined = true;

            if (!p->fault_tx_abort_inflight)
            {
                p->fault_tx_abort_inflight = true;

                if (UART_Transport_HW_AbortTx(
                        p->status.port) != UART_TRANSPORT_OK)
                {
                    failed = true;
                }
            }
        }

        if (failed)
        {
            fault_shutdown_failed(p);
            return;
        }
    }

    if (UART_Transport_HW_GetQuiescence(
            p->status.port, &quiet) &&
        quiet.rx_quiet &&
        quiet.tx_quiet &&
        quiet.tx_wire_idle)
    {
        /*
         * Diagnostic shutdown completion only.
         * Ownership and queued metadata remain quarantined.
         */
        p->fault_shutdown_complete = true;

        UART_Transport_Deadline_Stop(
            &p->fault_deadline);

        return;
    }

    if (UART_Transport_Deadline_IsExpired(
            &p->fault_deadline,
            UART_Transport_HW_GetTimeUs()))
    {
        fault_shutdown_failed(p);
    }
}

static void process_port(TransportPort_t *p)
{
    if (p->status.rx_state == UART_TRANSPORT_RX_FAULT ||
        p->status.tx_state == UART_TRANSPORT_TX_FAULT)
    {
        /*
         * Preserve lost-event accounting even when
         * the event queue is no longer consumable.
         */
        UART_Transport_HW_EventStatus_t fault_events;

        if (UART_Transport_HW_GetEventStatus(
                p->status.port, &fault_events))
        {
            if (fault_events.dropped > p->observed_event_drops)
            {
                add_counter(
                    &p->stats.lost_events,
                    (size_t)(fault_events.dropped -
                             p->observed_event_drops));
            }

            p->observed_event_drops = fault_events.dropped;

            if (fault_events.overflow)
            {
                p->status.error_flags |=
                    UART_TRANSPORT_ERROR_EVENT_LOSS;

                p->fault_quarantined = true;
            }

            if (fault_events.pending != 0U)
            {
                p->fault_quarantined = true;
            }
        }
        else
        {
            p->fault_quarantined = true;
        }

        service_fault_shutdown(p);
        return;
    }

    UART_Transport_Event_t event;

    if (!check_event_queue(p))
    {
        return;
    }

    /*
     * Bound work per port per main-loop iteration.
     */
    for (size_t i = 0U;
         i < UART_TRANSPORT_EVENT_QUEUE_DEPTH;
         ++i)
    {
        if (!UART_Transport_HW_PopEvent(
                p->status.port, &event))
        {
            break;
        }

        if (!check_event_queue(p))
        {
            return;
        }

        consume_event(p, &event);
    }

    UART_Transport_HW_EventStatus_t pending;

    if (!check_event_queue(p))
    {
        return;
    }

    if (!UART_Transport_HW_GetEventStatus(
            p->status.port, &pending))
    {
        enter_fault(
            p,
            UART_TRANSPORT_ERROR_INTERNAL,
            UART_TRANSPORT_INTERNAL_ERROR);

        return;
    }

    /*
     * Drain existing metadata before starting new work.
     */
    service_abort(
        p,
        !pending.overflow &&
        (pending.pending == 0U));

    service_tx_deadline(p);

    if (pending.overflow || (pending.pending != 0U))
    {
        return;
    }

    if (p->stop_requested)
    {
        if (!p->rx_owned && !p->tx_owned &&
            (p->status.error_flags ==
             UART_TRANSPORT_ERROR_NONE))
        {
            p->status.rx_state =
                UART_TRANSPORT_RX_STOPPED;

            p->status.tx_state =
                UART_TRANSPORT_TX_STOPPED;

            p->stop_requested = false;
        }

        return;
    }

    if (!p->running ||
        (p->status.error_flags !=
         UART_TRANSPORT_ERROR_NONE))
    {
        return;
    }

    if ((p->status.rx_state == UART_TRANSPORT_RX_ABORTING) ||
        (p->status.tx_state == UART_TRANSPORT_TX_ABORTING))
    {
        return;
    }

    schedule_tx(p);

    if (!p->running)
    {
        return;
    }

    if (!p->rx_owned &&
        (!p->config.rs485 ||
         (!p->tx_owned && (p->frame_count == 0U))))
    {
        /*
         * arm_rx performs the directional barrier for
         * both RS485 and independent Daisy-chain RX.
         */
        (void)arm_rx(p);
    }
}

UART_Transport_Result_t UART_Transport_Init(void)
{
    if (initialized)
    {
        return UART_TRANSPORT_OK;
    }

    for (unsigned int i = 0U;
         i < (unsigned int)UART_TRANSPORT_PORT_COUNT;
         ++i)
    {
        TransportPort_t *p = &ports[i];

        memset(p, 0, sizeof(*p));

        UART_Transport_TxToken_Init(&p->tx_tracker);

        if (!UART_Transport_ConfigGet(
                (UART_Transport_Port_t)i, &p->config))
        {
            return UART_TRANSPORT_INTERNAL_ERROR;
        }

        if ((p->config.tx_frame_queue_depth == 0U) ||
            (p->config.tx_frame_queue_depth >
             UART_TRANSPORT_TX_FRAME_QUEUE_DEPTH))
        {
            return UART_TRANSPORT_INTERNAL_ERROR;
        }

        if (!RingBuffer_Init(
                &p->rx_ring,
                buffers[i].rx_storage,
                p->config.rx_ring_size) ||
            !RingBuffer_Init(
                &p->tx_ring,
                buffers[i].tx_storage,
                p->config.tx_ring_size))
        {
            return UART_TRANSPORT_INTERNAL_ERROR;
        }

        p->rx_staging = buffers[i].rx_staging;
        p->tx_staging = buffers[i].tx_staging;

        p->status.port = (UART_Transport_Port_t)i;
        p->status.initialized = true;
        p->status.available = false;

        p->status.rx_mode = p->config.rx_mode;
        p->status.tx_mode = p->config.tx_mode;

        p->status.rx_state = UART_TRANSPORT_RX_STOPPED;
        p->status.tx_state = UART_TRANSPORT_TX_STOPPED;

        p->status.error_flags = UART_TRANSPORT_ERROR_NONE;
        p->status.last_result = UART_TRANSPORT_OK;
    }

    initialized = true;

    return UART_TRANSPORT_OK;
}

UART_Transport_Result_t UART_Transport_Start(
    UART_Transport_Port_t port)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    TransportPort_t *p = &ports[port];

    if (p->running)
    {
        return record(p, UART_TRANSPORT_OK);
    }

    if (p->stop_requested ||
        p->rx_owned ||
        p->tx_owned ||
        (p->status.error_flags !=
         UART_TRANSPORT_ERROR_NONE))
    {
        return record(p, UART_TRANSPORT_INVALID_STATE);
    }

    p->status.available =
        UART_Transport_HW_IsAvailable(port);

    if (!p->status.available)
    {
        return record(p, UART_TRANSPORT_NOT_AVAILABLE);
    }

    UART_Transport_HW_EventStatus_t pending;

    if (!UART_Transport_HW_GetEventStatus(
            port, &pending))
    {
        enter_fault(
            p,
            UART_TRANSPORT_ERROR_INTERNAL,
            UART_TRANSPORT_INTERNAL_ERROR);

        return UART_TRANSPORT_INTERNAL_ERROR;
    }

    if (pending.overflow ||
        (pending.pending != 0U))
    {
        enter_fault(
            p,
            pending.overflow ?
                UART_TRANSPORT_ERROR_EVENT_LOSS :
                UART_TRANSPORT_ERROR_INVALID_EVENT,
            UART_TRANSPORT_INVALID_STATE);

        return UART_TRANSPORT_INVALID_STATE;
    }

    /*
     * Explicit start must not reuse staging while
     * hardware or dedicated IRQ activity is unresolved.
     *
     * A busy barrier is retryable. Do not start hardware
     * and do not change ownership on this path.
     */
    if (!UART_Transport_HW_CheckRecoveryBarrier(port))
    {
        return record(p, UART_TRANSPORT_BUSY);
    }

    p->running = true;
    p->status.tx_state = UART_TRANSPORT_TX_IDLE;

    result = arm_rx(p);

    if ((result == UART_TRANSPORT_BUSY) &&
        !p->rx_owned &&
        (p->status.error_flags ==
         UART_TRANSPORT_ERROR_NONE))
    {
        /*
         * Barrier deferred the start before ownership.
         * Keep explicit Start retryable.
         */
        p->running = false;
        p->status.rx_state = UART_TRANSPORT_RX_STOPPED;
        p->status.tx_state = UART_TRANSPORT_TX_STOPPED;
    }

    return record(p, result);
}

UART_Transport_Result_t UART_Transport_Stop(
    UART_Transport_Port_t port)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    TransportPort_t *p = &ports[port];

    if (p->status.error_flags !=
        UART_TRANSPORT_ERROR_NONE)
    {
        return record(
            p, UART_TRANSPORT_INVALID_STATE);
    }

    p->running = false;
    p->stop_requested = true;

    discard_tx_queue(p);

    if (p->rx_owned)
    {
        result = request_rx_abort(p);

        if (result != UART_TRANSPORT_OK)
        {
            return record(p, result);
        }
    }
    else
    {
        p->status.rx_state =
            UART_TRANSPORT_RX_STOPPED;
    }

    if (p->tx_owned)
    {
        result = request_tx_abort(p);

        if (result != UART_TRANSPORT_OK)
        {
            return record(p, result);
        }
    }
    else
    {
        p->status.tx_state =
            UART_TRANSPORT_TX_STOPPED;
    }

    if (!p->rx_owned && !p->tx_owned)
    {
        p->stop_requested = false;
    }

    return record(p, UART_TRANSPORT_OK);
}

void UART_Transport_Process(void)
{
    if (!initialized)
    {
        return;
    }

    for (unsigned int i = 0U;
         i < (unsigned int)UART_TRANSPORT_PORT_COUNT;
         ++i)
    {
        process_port(&ports[i]);
    }
}

static UART_Transport_Result_t read_rx(
    UART_Transport_Port_t port,
    uint8_t *destination,
    size_t length,
    size_t *bytes_read,
    bool consume)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    TransportPort_t *p = &ports[port];

    if ((destination == NULL) || (bytes_read == NULL))
    {
        return record(p, UART_TRANSPORT_INVALID_ARGUMENT);
    }

    *bytes_read = 0U;

    if (length == 0U)
    {
        return record(p, UART_TRANSPORT_OK);
    }

    if (consume)
    {
        *bytes_read = RingBuffer_Read(
            &p->rx_ring, destination, length);

        add_counter(&p->stats.rx_read_bytes, *bytes_read);
    }
    else
    {
        *bytes_read = RingBuffer_Peek(
            &p->rx_ring, destination, length);
    }

    return record(
        p,
        (*bytes_read != 0U) ?
            UART_TRANSPORT_OK : UART_TRANSPORT_NO_DATA);
}

UART_Transport_Result_t UART_Transport_Read(
    UART_Transport_Port_t port,
    uint8_t *destination,
    size_t length,
    size_t *bytes_read)
{
    return read_rx(
        port, destination, length, bytes_read, true);
}

UART_Transport_Result_t UART_Transport_Peek(
    UART_Transport_Port_t port,
    uint8_t *destination,
    size_t length,
    size_t *bytes_read)
{
    return read_rx(
        port, destination, length, bytes_read, false);
}

UART_Transport_Result_t UART_Transport_GetRxAvailable(
    UART_Transport_Port_t port,
    size_t *available)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    if (available == NULL)
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    *available = RingBuffer_GetUsed(&ports[port].rx_ring);

    return UART_TRANSPORT_OK;
}

UART_Transport_Result_t UART_Transport_SubmitTx(
    UART_Transport_Port_t port,
    const uint8_t *data,
    size_t length)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    TransportPort_t *p = &ports[port];

    if ((data == NULL) ||
        (length == 0U) ||
        (length > p->config.max_tx_frame_size))
    {
        return reject_tx(p, UART_TRANSPORT_INVALID_ARGUMENT);
    }

    if (!p->status.available)
    {
        return reject_tx(p, UART_TRANSPORT_NOT_AVAILABLE);
    }

    if (!p->running ||
        p->stop_requested ||
        (p->status.error_flags !=
         UART_TRANSPORT_ERROR_NONE) ||
        ((p->status.tx_state != UART_TRANSPORT_TX_IDLE) &&
         (p->status.tx_state != UART_TRANSPORT_TX_ACTIVE)))
    {
        return reject_tx(p, UART_TRANSPORT_INVALID_STATE);
    }

    if (p->tx_tracker.current.state !=
        UART_TRANSPORT_TX_TOKEN_IDLE)
    {
        return reject_tx(p, UART_TRANSPORT_BUSY);
    }

    return enqueue_tx(p, data, length);
}

UART_Transport_Result_t UART_Transport_SubmitTxTracked(
    UART_Transport_Port_t port,
    const uint8_t *data,
    size_t length,
    UART_Transport_TxToken_t *token)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    TransportPort_t *p = &ports[port];

    if ((data == NULL) ||
        (token == NULL) ||
        (length == 0U) ||
        (length > p->config.max_tx_frame_size))
    {
        return reject_tx(
            p, UART_TRANSPORT_INVALID_ARGUMENT);
    }

    if (!p->status.available)
    {
        return reject_tx(
            p, UART_TRANSPORT_NOT_AVAILABLE);
    }

    if (!p->running ||
        p->stop_requested ||
        (p->status.error_flags !=
         UART_TRANSPORT_ERROR_NONE))
    {
        return reject_tx(
            p, UART_TRANSPORT_INVALID_STATE);
    }

    if (p->tx_owned ||
        p->tracked_tx_active ||
        (p->frame_count != 0U) ||
        (p->status.tx_state != UART_TRANSPORT_TX_IDLE) ||
        (p->tx_tracker.current.state !=
         UART_TRANSPORT_TX_TOKEN_IDLE))
    {
        return reject_tx(p, UART_TRANSPORT_BUSY);
    }

    if (RingBuffer_GetUsed(&p->tx_ring) != 0U)
    {
        enter_fault(
            p,
            UART_TRANSPORT_ERROR_INTERNAL,
            UART_TRANSPORT_INTERNAL_ERROR);

        return reject_tx(
            p, UART_TRANSPORT_INTERNAL_ERROR);
    }

    if (RingBuffer_GetFree(&p->tx_ring) < length)
    {
        return reject_tx(p, UART_TRANSPORT_NO_SPACE);
    }

    UART_Transport_TxToken_t candidate;

    if (!UART_Transport_TxToken_Begin(
            &p->tx_tracker, &candidate))
    {
        return reject_tx(
            p, UART_TRANSPORT_NOT_AVAILABLE);
    }

    result = enqueue_tx(p, data, length);

    if (result != UART_TRANSPORT_OK)
    {
        /*
         * No token has been published to the caller.
         * Preserve sequence monotonicity.
         */
        fail_tracked_tx(p);

        (void)UART_Transport_TxToken_Release(
            &p->tx_tracker, candidate);

        return result;
    }

    *token = candidate;

    return UART_TRANSPORT_OK;
}

UART_Transport_Result_t UART_Transport_GetTxCompletion(
    UART_Transport_Port_t port,
    UART_Transport_TxToken_t token,
    UART_Transport_TxTokenResult_t *completion)
{
    const UART_Transport_Result_t result =
        check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    if ((completion == NULL) ||
        (token == UART_TRANSPORT_TX_TOKEN_INVALID))
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    if (!UART_Transport_TxToken_Get(
            &ports[port].tx_tracker,
            token,
            completion))
    {
        return UART_TRANSPORT_NO_DATA;
    }

    return UART_TRANSPORT_OK;
}

UART_Transport_Result_t UART_Transport_ReleaseTxCompletion(
    UART_Transport_Port_t port,
    UART_Transport_TxToken_t token)
{
    const UART_Transport_Result_t result =
        check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    if (token == UART_TRANSPORT_TX_TOKEN_INVALID)
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    TransportPort_t *p = &ports[port];
    UART_Transport_TxTokenResult_t completion;

    if (!UART_Transport_TxToken_Get(
            &p->tx_tracker, token, &completion))
    {
        return UART_TRANSPORT_NO_DATA;
    }

    if ((completion.state ==
         UART_TRANSPORT_TX_TOKEN_PENDING) ||
        p->tx_owned ||
        p->tracked_tx_active ||
        (p->frame_count != 0U) ||
        (p->active_tx_length != 0U))
    {
        return UART_TRANSPORT_BUSY;
    }

    if (p->fault_quarantined ||
        p->fault_shutdown_failed)
    {
        return UART_TRANSPORT_NOT_AVAILABLE;
    }

    /*
     * Releasing a terminal software completion record does
     * not start hardware or transfer buffer ownership.
     *
     * RS485 RX may already be armed. The full directional
     * barrier remains required before the next hardware TX.
     *
     * Pending operations and quarantined faults are rejected
     * by the ownership and fault checks above.
     */

    if (!UART_Transport_TxToken_Release(
            &p->tx_tracker, token))
    {
        return UART_TRANSPORT_INVALID_STATE;
    }

    return UART_TRANSPORT_OK;
}

UART_Transport_Result_t UART_Transport_GetStatus(
    UART_Transport_Port_t port,
    UART_Transport_Status_t *status)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    if (status == NULL)
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    TransportPort_t *p = &ports[port];

    *status = p->status;

    status->rx_used = RingBuffer_GetUsed(&p->rx_ring);
    status->rx_free = RingBuffer_GetFree(&p->rx_ring);

    status->tx_used = RingBuffer_GetUsed(&p->tx_ring);
    status->tx_free = RingBuffer_GetFree(&p->tx_ring);

    return UART_TRANSPORT_OK;
}

UART_Transport_Result_t UART_Transport_GetStatistics(
    UART_Transport_Port_t port,
    UART_Transport_Statistics_t *statistics)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    if (statistics == NULL)
    {
        return UART_TRANSPORT_INVALID_ARGUMENT;
    }

    *statistics = ports[port].stats;

    return UART_TRANSPORT_OK;
}

UART_Transport_Result_t UART_Transport_ClearStatistics(
    UART_Transport_Port_t port)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    TransportPort_t *p = &ports[port];

    memset(&p->stats, 0, sizeof(p->stats));

    return record(p, UART_TRANSPORT_OK);
}

UART_Transport_Result_t UART_Transport_AbortTx(
    UART_Transport_Port_t port)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    TransportPort_t *p = &ports[port];

    if (p->status.error_flags !=
        UART_TRANSPORT_ERROR_NONE)
    {
        return record(
            p, UART_TRANSPORT_INVALID_STATE);
    }

    discard_tx_queue(p);

    if (!p->tx_owned)
    {
        return record(p, UART_TRANSPORT_OK);
    }

    result = request_tx_abort(p);

    return record(p, result);
}

UART_Transport_Result_t UART_Transport_Recover(
    UART_Transport_Port_t port)
{
    UART_Transport_Result_t result = check_port(port);

    if (result != UART_TRANSPORT_OK)
    {
        return result;
    }

    TransportPort_t *p = &ports[port];

    add_counter(&p->stats.recovery_attempts, 1U);

    if (p->status.rx_state != UART_TRANSPORT_RX_FAULT ||
        p->status.tx_state != UART_TRANSPORT_TX_FAULT)
    {
        add_counter(&p->stats.recovery_failures, 1U);
        return record(p, UART_TRANSPORT_INVALID_STATE);
    }

    if (p->fault_shutdown_failed ||
        p->fault_quarantined ||
        p->rx_owned ||
        p->tx_owned ||
        p->fault_rx_abort_inflight ||
        p->fault_tx_abort_inflight ||
        (p->active_tx_length != 0U))
    {
        /*
         * No reuse after an uncertain DMA/IT lifetime.
         * IRQ and callback isolation must be proven first.
         */
        add_counter(&p->stats.recovery_failures, 1U);
        return record(p, UART_TRANSPORT_NOT_AVAILABLE);
    }

    if (!p->fault_shutdown_complete)
    {
        add_counter(&p->stats.recovery_failures, 1U);
        return record(p, UART_TRANSPORT_BUSY);
    }

    /*
     * Ownership and fault-shutdown eligibility were
     * checked above. The hardware adapter additionally
     * verifies dedicated IRQ state and event consistency.
     *
     * A failed barrier must not release quarantine.
     */
    if (!UART_Transport_HW_CheckRecoveryBarrier(port))
    {
        p->fault_quarantined = true;

        add_counter(&p->stats.recovery_failures, 1U);
        return record(p, UART_TRANSPORT_HARDWARE_ERROR);
    }

    /*
     * Recovery is intentionally limited to faults for
     * which no asynchronous operation is quarantined.
     *
     * Do not reset the event FIFO here.
     * Do not start RX or TX.
     */
    discard_tx_queue(p);

    p->running = false;
    p->stop_requested = false;

    p->rx_abort_confirmed = false;
    p->tx_abort_confirmed = false;
    p->tx_timeout_pending = false;

    p->fault_shutdown_started = false;
    p->fault_shutdown_complete = false;
    p->fault_shutdown_failed = false;
    p->fault_quarantined = false;

    UART_Transport_Deadline_Stop(&p->tx_deadline);
    UART_Transport_Deadline_Stop(&p->rx_abort_deadline);
    UART_Transport_Deadline_Stop(&p->tx_abort_deadline);
    UART_Transport_Deadline_Stop(&p->fault_deadline);

    p->status.rx_state = UART_TRANSPORT_RX_STOPPED;
    p->status.tx_state = UART_TRANSPORT_TX_STOPPED;

    p->status.error_flags = UART_TRANSPORT_ERROR_NONE;

    return record(p, UART_TRANSPORT_OK);
}
