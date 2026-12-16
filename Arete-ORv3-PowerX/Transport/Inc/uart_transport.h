#ifndef UART_TRANSPORT_H
#define UART_TRANSPORT_H

#include "uart_transport_types.h"
#include "uart_transport_tx_token.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * UART Transport public interface.
 *
 * Context:
 * All public functions are main-context only.
 * Calls from ISR or concurrent callers are not supported.
 *
 * Transport is independent of application protocols.
 * No HAL, RTOS, Device Manager or dynamic allocation
 * dependency is exposed by this interface.
 */

/*
 * Initialize software state.
 * Repeated initialization must not discard live data.
 * Initialization must not arm RX or transmit data.
 */
UART_Transport_Result_t UART_Transport_Init(void);

/*
 * Explicit request to start the selected port.
 * Starting a port must not submit application TX data.
 */
UART_Transport_Result_t UART_Transport_Start(
    UART_Transport_Port_t port);

/*
 * Request shutdown of RX and TX.
 * A successful return means the request was accepted.
 * Final shutdown can require asynchronous completion.
 * Buffers remain owned until hardware quiescence.
 * Pending TX frames are discarded, not retried.
 */
UART_Transport_Result_t UART_Transport_Stop(
    UART_Transport_Port_t port);

/*
 * Cooperative main-loop service.
 * Processes pending events and state transitions.
 * Must remain non-blocking.
 */
void UART_Transport_Process(void);

/*
 * Read up to length bytes from the RX ring.
 * Successful reads consume the returned bytes.
 * Partial reads are allowed.
 *
 * Destination and bytes_read must be valid.
 * Destination must not alias internal storage.
 * A valid zero-length request succeeds with zero bytes.
 * An empty nonzero request returns NO_DATA.
 */
UART_Transport_Result_t UART_Transport_Read(
    UART_Transport_Port_t port,
    uint8_t *destination,
    size_t length,
    size_t *bytes_read);

/*
 * Same transfer rules as Read, without consuming bytes.
 */
UART_Transport_Result_t UART_Transport_Peek(
    UART_Transport_Port_t port,
    uint8_t *destination,
    size_t length,
    size_t *bytes_read);

/*
 * Return the number of readable RX ring bytes.
 */
UART_Transport_Result_t UART_Transport_GetRxAvailable(
    UART_Transport_Port_t port,
    size_t *available);

/*
 * Submit exactly one complete TX frame.
 *
 * The frame must be nonempty and must fit the configured
 * TX staging buffer. The transport copies caller data.
 *
 * Submission is all-or-nothing. If byte storage or frame
 * metadata capacity is insufficient, return NO_SPACE
 * without modifying the queue.
 *
 * Frames retain their boundaries and FIFO order.
 * OK means accepted into the software queue, not that
 * transmission has completed.
 *
 * No automatic retry of partially transmitted frames.
 * A protocol requiring per-frame acknowledgements must
 * serialize its outstanding requests or add an explicit
 * completion-tracking interface.
 */
UART_Transport_Result_t UART_Transport_SubmitTx(
    UART_Transport_Port_t port,
    const uint8_t *data,
    size_t length);

/*
 * Submit one exclusively tracked TX operation.
 * Legacy TX must be idle and its queue empty.
 * Output token is unchanged on rejection.
 * OK means accepted, not transmitted.
 */
UART_Transport_Result_t UART_Transport_SubmitTxTracked(
    UART_Transport_Port_t port,
    const uint8_t *data,
    size_t length,
    UART_Transport_TxToken_t *token);

/*
 * Query a retained operation result.
 * Token identity is local to the selected port.
 * Pending and terminal results are returned with OK.
 */
UART_Transport_Result_t UART_Transport_GetTxCompletion(
    UART_Transport_Port_t port,
    UART_Transport_TxToken_t token,
    UART_Transport_TxTokenResult_t *completion);

/*
 * Release a terminal result only after TX ownership
 * and the transport ownership and fault checks permit release. The hardware TX barrier is required before the next hardware TX.
 * Does not recover a faulted port.
 */
UART_Transport_Result_t UART_Transport_ReleaseTxCompletion(
    UART_Transport_Port_t port,
    UART_Transport_TxToken_t token);

/*
 * Copy a coherent software status snapshot.
 */
UART_Transport_Result_t UART_Transport_GetStatus(
    UART_Transport_Port_t port,
    UART_Transport_Status_t *status);

/*
 * Copy a statistics snapshot.
 */
UART_Transport_Result_t UART_Transport_GetStatistics(
    UART_Transport_Port_t port,
    UART_Transport_Statistics_t *statistics);

/*
 * Reset statistics counters only.
 * Does not clear latched operational errors.
 */
UART_Transport_Result_t UART_Transport_ClearStatistics(
    UART_Transport_Port_t port);

/*
 * Request abort of active TX and discard queued frames.
 * Buffer reuse requires confirmed abort completion.
 * Aborted data must never be automatically retransmitted.
 */
UART_Transport_Result_t UART_Transport_AbortTx(
    UART_Transport_Port_t port);

/*
 * Explicit recovery request.
 * Recovery requires confirmed hardware quiescence.
 * Never retransmit previously aborted data.
 * Latched errors are cleared only after successful
 * recovery. Recovery does not submit application data.
 */
UART_Transport_Result_t UART_Transport_Recover(
    UART_Transport_Port_t port);

#ifdef __cplusplus
}
#endif

#endif /* UART_TRANSPORT_H */
