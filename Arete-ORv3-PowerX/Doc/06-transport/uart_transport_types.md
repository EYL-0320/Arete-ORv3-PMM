# uart_transport_types — 設計與實作

## 模組責任與設計原理

以 ring、staging、event、timeout 與 tracked TX 分離資料和硬體生命週期；完成事件不等於 Modbus wire timing。



## 執行流程

```mermaid
flowchart TD
 N0["檢查輸入與 context"]
 N1["執行模組操作"]
 N2["更新狀態或輸出"]
 N3["回傳結果"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| UART_Transport_Port_t | enum | UART_TRANSPORT_PORT_UPSTREAM_RS485 = 0 |
| UART_Transport_Port_t | enum | UART_TRANSPORT_PORT_DOWNSTREAM_RS485 |
| UART_Transport_Port_t | enum | UART_TRANSPORT_PORT_DAISY_CHAIN |
| UART_Transport_Port_t | enum | UART_TRANSPORT_PORT_COUNT |
| UART_Transport_Mode_t | enum | UART_TRANSPORT_MODE_NONE = 0 |
| UART_Transport_Mode_t | enum | UART_TRANSPORT_MODE_DMA |
| UART_Transport_Mode_t | enum | UART_TRANSPORT_MODE_INTERRUPT |
| UART_Transport_Result_t | enum | UART_TRANSPORT_OK = 0 |
| UART_Transport_Result_t | enum | UART_TRANSPORT_INVALID_ARGUMENT |
| UART_Transport_Result_t | enum | UART_TRANSPORT_INVALID_PORT |
| UART_Transport_Result_t | enum | UART_TRANSPORT_NOT_INITIALIZED |
| UART_Transport_Result_t | enum | UART_TRANSPORT_NOT_AVAILABLE |
| UART_Transport_Result_t | enum | UART_TRANSPORT_INVALID_STATE |
| UART_Transport_Result_t | enum | UART_TRANSPORT_BUSY |
| UART_Transport_Result_t | enum | UART_TRANSPORT_NO_SPACE |
| UART_Transport_Result_t | enum | UART_TRANSPORT_NO_DATA |
| UART_Transport_Result_t | enum | UART_TRANSPORT_TIMEOUT |
| UART_Transport_Result_t | enum | UART_TRANSPORT_HARDWARE_ERROR |
| UART_Transport_Result_t | enum | UART_TRANSPORT_ABORTED |
| UART_Transport_Result_t | enum | UART_TRANSPORT_INTERNAL_ERROR |
| UART_Transport_RxState_t | enum | UART_TRANSPORT_RX_STOPPED = 0 |
| UART_Transport_RxState_t | enum | UART_TRANSPORT_RX_ARMED |
| UART_Transport_RxState_t | enum | UART_TRANSPORT_RX_DATA_PENDING |
| UART_Transport_RxState_t | enum | UART_TRANSPORT_RX_ABORTING |
| UART_Transport_RxState_t | enum | UART_TRANSPORT_RX_FAULT |
| UART_Transport_TxState_t | enum | UART_TRANSPORT_TX_STOPPED = 0 |
| UART_Transport_TxState_t | enum | UART_TRANSPORT_TX_IDLE |
| UART_Transport_TxState_t | enum | UART_TRANSPORT_TX_ACTIVE |
| UART_Transport_TxState_t | enum | UART_TRANSPORT_TX_ABORTING |
| UART_Transport_TxState_t | enum | UART_TRANSPORT_TX_FAULT |
| UART_Transport_RxEvent_t | enum | UART_TRANSPORT_RX_EVENT_NONE = 0 |
| UART_Transport_RxEvent_t | enum | UART_TRANSPORT_RX_EVENT_IDLE |
| UART_Transport_RxEvent_t | enum | UART_TRANSPORT_RX_EVENT_COMPLETE |
| UART_Transport_RxEvent_t | enum | UART_TRANSPORT_RX_EVENT_HALF |
| UART_Transport_Statistics_t | struct | uint32_t rx_received_bytes |
| UART_Transport_Statistics_t | struct | uint32_t rx_enqueued_bytes |
| UART_Transport_Statistics_t | struct | uint32_t rx_read_bytes |
| UART_Transport_Statistics_t | struct | uint32_t rx_dropped_bytes |
| UART_Transport_Statistics_t | struct | uint32_t rx_idle_events |
| UART_Transport_Statistics_t | struct | uint32_t rx_complete_events |
| UART_Transport_Statistics_t | struct | uint32_t rx_half_events |
| UART_Transport_Statistics_t | struct | uint32_t rx_overflow_events |
| UART_Transport_Statistics_t | struct | uint32_t rx_rearm_failures |
| UART_Transport_Statistics_t | struct | uint32_t tx_accepted_bytes |
| UART_Transport_Statistics_t | struct | uint32_t tx_completed_bytes |
| UART_Transport_Statistics_t | struct | uint32_t tx_discarded_bytes |
| UART_Transport_Statistics_t | struct | uint32_t tx_started_operations |
| UART_Transport_Statistics_t | struct | uint32_t tx_completed_operations |
| UART_Transport_Statistics_t | struct | uint32_t tx_aborted_operations |
| UART_Transport_Statistics_t | struct | uint32_t tx_rejected_requests |
| UART_Transport_Statistics_t | struct | uint32_t tx_start_failures |
| UART_Transport_Statistics_t | struct | uint32_t parity_errors |
| UART_Transport_Statistics_t | struct | uint32_t framing_errors |
| UART_Transport_Statistics_t | struct | uint32_t noise_errors |
| UART_Transport_Statistics_t | struct | uint32_t overrun_errors |
| UART_Transport_Statistics_t | struct | uint32_t dma_errors |
| UART_Transport_Statistics_t | struct | uint32_t unknown_hardware_errors |
| UART_Transport_Statistics_t | struct | uint32_t rx_timeouts |
| UART_Transport_Statistics_t | struct | uint32_t tx_timeouts |
| UART_Transport_Statistics_t | struct | uint32_t abort_failures |
| UART_Transport_Statistics_t | struct | uint32_t invalid_events |
| UART_Transport_Statistics_t | struct | uint32_t lost_events |
| UART_Transport_Statistics_t | struct | uint32_t recovery_attempts |
| UART_Transport_Statistics_t | struct | uint32_t recovery_failures |
| UART_Transport_Status_t | struct | UART_Transport_Port_t port |
| UART_Transport_Status_t | struct | bool initialized |
| UART_Transport_Status_t | struct | bool available |
| UART_Transport_Status_t | struct | UART_Transport_Mode_t rx_mode |
| UART_Transport_Status_t | struct | UART_Transport_Mode_t tx_mode |
| UART_Transport_Status_t | struct | UART_Transport_RxState_t rx_state |
| UART_Transport_Status_t | struct | UART_Transport_TxState_t tx_state |
| UART_Transport_Status_t | struct | size_t rx_used |
| UART_Transport_Status_t | struct | size_t rx_free |
| UART_Transport_Status_t | struct | size_t tx_used |
| UART_Transport_Status_t | struct | size_t tx_free |
| UART_Transport_Status_t | struct | UART_Transport_ErrorFlags_t error_flags |
| UART_Transport_Status_t | struct | UART_Transport_Result_t last_result |

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| UART_TRANSPORT_ERROR_NONE | UINT32_C(0) |
| UART_TRANSPORT_ERROR_PARITY | (UINT32_C(1) << 0) |
| UART_TRANSPORT_ERROR_FRAMING | (UINT32_C(1) << 1) |
| UART_TRANSPORT_ERROR_NOISE | (UINT32_C(1) << 2) |
| UART_TRANSPORT_ERROR_OVERRUN | (UINT32_C(1) << 3) |
| UART_TRANSPORT_ERROR_DMA | (UINT32_C(1) << 4) |
| UART_TRANSPORT_ERROR_RX_OVERFLOW | (UINT32_C(1) << 5) |
| UART_TRANSPORT_ERROR_EVENT_LOSS | (UINT32_C(1) << 6) |
| UART_TRANSPORT_ERROR_INVALID_EVENT | (UINT32_C(1) << 7) |
| UART_TRANSPORT_ERROR_RX_TIMEOUT | (UINT32_C(1) << 8) |
| UART_TRANSPORT_ERROR_TX_TIMEOUT | (UINT32_C(1) << 9) |
| UART_TRANSPORT_ERROR_ABORT_FAILED | (UINT32_C(1) << 10) |
| UART_TRANSPORT_ERROR_START_FAILED | (UINT32_C(1) << 11) |
| UART_TRANSPORT_ERROR_UNKNOWN_HW | (UINT32_C(1) << 12) |
| UART_TRANSPORT_ERROR_INTERNAL | (UINT32_C(1) << 13) |

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
