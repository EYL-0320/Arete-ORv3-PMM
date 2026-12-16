# uart_transport — 設計與實作

## 模組責任與設計原理

每 port 使用 RX/TX ring 與 staging，ISR 發布事件，main 消費事件並推進傳輸；staging 在完成或確認 abort 前不可重用。

以 ring、staging、event、timeout 與 tracked TX 分離資料和硬體生命週期；完成事件不等於 Modbus wire timing。

## 執行流程

```mermaid
flowchart TD
 N0["初始化"]
 N1["消費事件"]
 N2["處理 RX/TX"]
 N3["檢查 timeout"]
 N4["確認 abort 或復原"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
 N3 --> N4
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| UART_Transport_Init | UART_Transport_Result_t | void | 初始化 context 並檢查前置條件 |
| UART_Transport_Start | UART_Transport_Result_t | UART_Transport_Port_t port | 啟動操作 |
| UART_Transport_Stop | UART_Transport_Result_t | UART_Transport_Port_t port | 停止操作 |
| UART_Transport_Process | void | void | 推進非同步處理與狀態 |
| UART_Transport_Read | UART_Transport_Result_t | UART_Transport_Port_t port, uint8_t *destination, size_t length, size_t *bytes_read | 讀取資料 |
| UART_Transport_Peek | UART_Transport_Result_t | UART_Transport_Port_t port, uint8_t *destination, size_t length, size_t *bytes_read | 查看資料而不消耗 |
| UART_Transport_GetRxAvailable | UART_Transport_Result_t | UART_Transport_Port_t port, size_t *available | 取得狀態或資料 |
| UART_Transport_SubmitTx | UART_Transport_Result_t | UART_Transport_Port_t port, const uint8_t *data, size_t length | 執行 SubmitTx 對應操作；依下列條件與回傳判定結果 |
| UART_Transport_SubmitTxTracked | UART_Transport_Result_t | UART_Transport_Port_t port, const uint8_t *data, size_t length, UART_Transport_TxToken_t *token | 執行 SubmitTxTracked 對應操作；依下列條件與回傳判定結果 |
| UART_Transport_GetTxCompletion | UART_Transport_Result_t | UART_Transport_Port_t port, UART_Transport_TxToken_t token, UART_Transport_TxTokenResult_t *completion | 取得狀態或資料 |
| UART_Transport_ReleaseTxCompletion | UART_Transport_Result_t | UART_Transport_Port_t port, UART_Transport_TxToken_t token | 執行 ReleaseTxCompletion 對應操作；依下列條件與回傳判定結果 |
| UART_Transport_GetStatus | UART_Transport_Result_t | UART_Transport_Port_t port, UART_Transport_Status_t *status | 取得狀態或資料 |
| UART_Transport_GetStatistics | UART_Transport_Result_t | UART_Transport_Port_t port, UART_Transport_Statistics_t *statistics | 取得狀態或資料 |
| UART_Transport_ClearStatistics | UART_Transport_Result_t | UART_Transport_Port_t port | 清除狀態 |
| UART_Transport_AbortTx | UART_Transport_Result_t | UART_Transport_Port_t port | 中止操作 |
| UART_Transport_Recover | UART_Transport_Result_t | UART_Transport_Port_t port | 嘗試復原 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `valid_port` | 無獨立設定列出 | `UART_TRANSPORT_PORT_COUNT` |
| `check_port` | 無獨立設定列出 | `UART_TRANSPORT_INVALID_PORT`、`UART_TRANSPORT_NOT_INITIALIZED`、`UART_TRANSPORT_OK` |
| `record` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `add_counter` | `amount`、`UINT32_MAX` | 依 API 契約／下層結果 |
| `reject_tx` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `fail_tracked_tx` | `tx_tracker`、`state`、`UART_TRANSPORT_TX_TOKEN_PENDING` | 依 API 契約／下層結果 |
| `discard_tx_queue` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `enqueue_tx` | `frame_count`、`config`、`tx_ring` | `UART_TRANSPORT_NO_SPACE`、`UART_TRANSPORT_INTERNAL_ERROR`、`UART_TRANSPORT_OK` |
| `enter_fault` | `status`、`rx_state`、`UART_TRANSPORT_RX_FAULT`、`tx_state`、`UART_TRANSPORT_TX_FAULT`、`rx_owned`、`tx_owned`、`UART_TRANSPORT_ERROR_EVENT_LOSS`、`UART_TRANSPORT_ERROR_INVALID_EVENT` | 依 API 契約／下層結果 |
| `abort_failed` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `request_rx_abort` | `rx_owned`、`status`、`rx_state`、`UART_TRANSPORT_RX_ABORTING`、`UART_TRANSPORT_RX_ARMED`、`rx_abort_deadline`、`UART_TRANSPORT_ABORT_TIMEOUT_US`、`result`、`UART_TRANSPORT_OK` | `UART_TRANSPORT_OK`、`UART_TRANSPORT_INVALID_STATE`、`UART_TRANSPORT_INTERNAL_ERROR` |
| `request_tx_abort` | `tx_owned`、`status`、`tx_state`、`UART_TRANSPORT_TX_ABORTING`、`UART_TRANSPORT_TX_ACTIVE`、`tx_abort_deadline`、`UART_TRANSPORT_ABORT_TIMEOUT_US`、`result`、`UART_TRANSPORT_OK` | `UART_TRANSPORT_OK`、`UART_TRANSPORT_INVALID_STATE`、`UART_TRANSPORT_INTERNAL_ERROR` |
| `invalid_event` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `check_event_queue` | `status`、`dropped`、`observed_event_drops` | `false`、`true` |
| `arm_rx` | `rx_owned`、`config`、`tx_owned`、`status`、`result`、`UART_TRANSPORT_OK` | `UART_TRANSPORT_BUSY` |
| `consume_rx` | `rx_owned`、`status`、`rx_state`、`UART_TRANSPORT_RX_ARMED`、`length`、`config`、`type`、`UART_TRANSPORT_EVENT_RX_HT`、`rx_mode` | `void` |
| `consume_error` | `flags`、`UART_TRANSPORT_ERROR_NONE`、`UART_TRANSPORT_ERROR_PARITY`、`UART_TRANSPORT_ERROR_FRAMING`、`UART_TRANSPORT_ERROR_NOISE`、`UART_TRANSPORT_ERROR_OVERRUN`、`UART_TRANSPORT_ERROR_DMA`、`UART_TRANSPORT_ERROR_UNKNOWN_HW` | 依 API 契約／下層結果 |
| `consume_event` | `type`、`UART_TRANSPORT_EVENT_ERROR`、`status`、`rx_state`、`UART_TRANSPORT_RX_FAULT`、`tx_state`、`UART_TRANSPORT_TX_FAULT`、`UART_TRANSPORT_RX_ABORTING`、`UART_TRANSPORT_TX_ABORTING` | `void` |
| `schedule_tx` | `running`、`stop_requested`、`tx_owned`、`status`、`tx_state`、`UART_TRANSPORT_TX_IDLE`、`frame_count`、`config`、`rx_owned` | `void` |
| `service_abort` | `rx_abort_confirmed`、`status`、`tx_abort_confirmed`、`tx_timeout_pending`、`rx_abort_deadline`、`tx_abort_deadline` | `void` |
| `service_tx_deadline` | `tx_owned`、`status`、`tx_state`、`UART_TRANSPORT_TX_ACTIVE`、`tx_deadline` | `void` |
| `fault_shutdown_failed` | `fault_shutdown_failed` | 依 API 契約／下層結果 |
| `service_fault_shutdown` | `fault_shutdown_failed`、`fault_shutdown_complete`、`fault_shutdown_started`、`fault_deadline`、`UART_TRANSPORT_ABORT_TIMEOUT_US`、`status`、`fault_rx_abort_inflight`、`UART_TRANSPORT_OK`、`fault_tx_abort_inflight` | `void` |
| `process_port` | `status`、`rx_state`、`UART_TRANSPORT_RX_FAULT`、`tx_state`、`UART_TRANSPORT_TX_FAULT`、`dropped`、`observed_event_drops`、`pending`、`stop_requested` | `void` |
| `UART_Transport_Init` | `config`、`tx_frame_queue_depth`、`UART_TRANSPORT_TX_FRAME_QUEUE_DEPTH`、`rx_ring`、`tx_ring` | `UART_TRANSPORT_OK`、`UART_TRANSPORT_INTERNAL_ERROR` |
| `UART_Transport_Start` | `result`、`UART_TRANSPORT_OK`、`running`、`stop_requested`、`rx_owned`、`tx_owned`、`status`、`error_flags`、`UART_TRANSPORT_ERROR_NONE` | `UART_TRANSPORT_OK`、`UART_TRANSPORT_INVALID_STATE`、`UART_TRANSPORT_NOT_AVAILABLE`、`UART_TRANSPORT_INTERNAL_ERROR`、`UART_TRANSPORT_BUSY` |
| `UART_Transport_Stop` | `result`、`UART_TRANSPORT_OK`、`status`、`error_flags`、`UART_TRANSPORT_ERROR_NONE`、`rx_owned`、`tx_owned` | `UART_TRANSPORT_INVALID_STATE`、`UART_TRANSPORT_OK` |
| `UART_Transport_Process` | 無獨立設定列出 | `void` |
| `read_rx` | `result`、`UART_TRANSPORT_OK`、`destination`、`bytes_read`、`length` | `UART_TRANSPORT_INVALID_ARGUMENT`、`UART_TRANSPORT_OK`、`0U`、`UART_TRANSPORT_NO_DATA` |
| `UART_Transport_Read` | 無獨立設定列出 | `true` |
| `UART_Transport_Peek` | 無獨立設定列出 | `false` |
| `UART_Transport_GetRxAvailable` | `result`、`UART_TRANSPORT_OK`、`available` | `UART_TRANSPORT_INVALID_ARGUMENT`、`UART_TRANSPORT_OK` |
| `UART_Transport_SubmitTx` | `result`、`UART_TRANSPORT_OK`、`data`、`length`、`config`、`status`、`running`、`stop_requested`、`error_flags` | `UART_TRANSPORT_INVALID_ARGUMENT`、`UART_TRANSPORT_NOT_AVAILABLE`、`UART_TRANSPORT_INVALID_STATE`、`UART_TRANSPORT_BUSY` |
| `UART_Transport_SubmitTxTracked` | `result`、`UART_TRANSPORT_OK`、`data`、`token`、`length`、`config`、`status`、`running`、`stop_requested` | `UART_TRANSPORT_INVALID_ARGUMENT`、`UART_TRANSPORT_NOT_AVAILABLE`、`UART_TRANSPORT_INVALID_STATE`、`UART_TRANSPORT_BUSY`、`UART_TRANSPORT_INTERNAL_ERROR`、`UART_TRANSPORT_NO_SPACE`、`UART_TRANSPORT_OK` |
| `UART_Transport_GetTxCompletion` | `result`、`UART_TRANSPORT_OK`、`completion`、`token`、`UART_TRANSPORT_TX_TOKEN_INVALID` | `UART_TRANSPORT_INVALID_ARGUMENT`、`UART_TRANSPORT_NO_DATA`、`UART_TRANSPORT_OK` |
| `UART_Transport_ReleaseTxCompletion` | `result`、`UART_TRANSPORT_OK`、`token`、`UART_TRANSPORT_TX_TOKEN_INVALID`、`tx_tracker`、`state`、`UART_TRANSPORT_TX_TOKEN_PENDING`、`tx_owned`、`tracked_tx_active` | `UART_TRANSPORT_INVALID_ARGUMENT`、`UART_TRANSPORT_NO_DATA`、`UART_TRANSPORT_BUSY`、`UART_TRANSPORT_NOT_AVAILABLE`、`UART_TRANSPORT_INVALID_STATE`、`UART_TRANSPORT_OK` |
| `UART_Transport_GetStatus` | `result`、`UART_TRANSPORT_OK`、`status` | `UART_TRANSPORT_INVALID_ARGUMENT`、`UART_TRANSPORT_OK` |
| `UART_Transport_GetStatistics` | `result`、`UART_TRANSPORT_OK`、`statistics` | `UART_TRANSPORT_INVALID_ARGUMENT`、`UART_TRANSPORT_OK` |
| `UART_Transport_ClearStatistics` | `result`、`UART_TRANSPORT_OK` | `UART_TRANSPORT_OK` |
| `UART_Transport_AbortTx` | `result`、`UART_TRANSPORT_OK`、`status`、`error_flags`、`UART_TRANSPORT_ERROR_NONE`、`tx_owned` | `UART_TRANSPORT_INVALID_STATE`、`UART_TRANSPORT_OK` |
| `UART_Transport_Recover` | `result`、`UART_TRANSPORT_OK`、`status`、`rx_state`、`UART_TRANSPORT_RX_FAULT`、`tx_state`、`UART_TRANSPORT_TX_FAULT`、`fault_shutdown_failed`、`fault_quarantined` | `UART_TRANSPORT_INVALID_STATE`、`UART_TRANSPORT_NOT_AVAILABLE`、`UART_TRANSPORT_BUSY`、`UART_TRANSPORT_HARDWARE_ERROR`、`UART_TRANSPORT_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

DMA normal mode 重啟存在間隙；不保證線上無遺失；不自動重送。
