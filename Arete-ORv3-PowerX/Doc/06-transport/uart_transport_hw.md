# uart_transport_hw — 設計與實作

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

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| UART_Transport_HW_IsAvailable | bool | UART_Transport_Port_t port | 判斷條件 |
| UART_Transport_HW_StartRx | UART_Transport_Result_t | UART_Transport_Port_t port, uint8_t *buffer, size_t length | 啟動操作 |
| UART_Transport_HW_StartTx | UART_Transport_Result_t | UART_Transport_Port_t port, const uint8_t *buffer, size_t length | 啟動操作 |
| UART_Transport_HW_AbortRx | UART_Transport_Result_t | UART_Transport_Port_t port | 中止操作 |
| UART_Transport_HW_AbortTx | UART_Transport_Result_t | UART_Transport_Port_t port | 中止操作 |
| UART_Transport_HW_GetState | UART_Transport_Result_t | UART_Transport_Port_t port, UART_Transport_HW_State_t *state | 取得狀態或資料 |
| UART_Transport_HW_GetError | UART_Transport_Result_t | UART_Transport_Port_t port, UART_Transport_ErrorFlags_t *errors | 取得狀態或資料 |
| UART_Transport_HW_PopEvent | bool | UART_Transport_Port_t port, UART_Transport_Event_t *event | 取出資料 |
| UART_Transport_HW_GetEventStatus | bool | UART_Transport_Port_t port, UART_Transport_HW_EventStatus_t *status | 取得狀態或資料 |
| UART_Transport_HW_MapError | UART_Transport_ErrorFlags_t | uint32_t error | 執行 MapError 對應操作；依下列條件與回傳判定結果 |
| UART_Transport_HW_GetQuiescence | bool | UART_Transport_Port_t port, UART_Transport_HW_Quiescence_t *snapshot | 取得狀態或資料 |
| UART_Transport_HW_GetTimeUs | uint32_t | void | 取得狀態或資料 |
| UART_Transport_HW_ResetEvents | bool | UART_Transport_Port_t port | 重設狀態；不等同硬體復原 |
| UART_Transport_HW_CheckIrqIdle | bool | UART_Transport_Port_t port | 執行 CheckIrqIdle 對應操作；依下列條件與回傳判定結果 |
| UART_Transport_HW_CheckRecoveryBarrier | bool | UART_Transport_Port_t port | 執行 CheckRecoveryBarrier 對應操作；依下列條件與回傳判定結果 |
| UART_Transport_HW_CheckRxBarrier | bool | UART_Transport_Port_t port | 執行 CheckRxBarrier 對應操作；依下列條件與回傳判定結果 |
| UART_Transport_HW_CheckTxBarrier | bool | UART_Transport_Port_t port | 執行 CheckTxBarrier 對應操作；依下列條件與回傳判定結果 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| UART_Transport_HW_State_t | struct | bool rx_ready |
| UART_Transport_HW_State_t | struct | bool tx_ready |
| UART_Transport_HW_EventStatus_t | struct | size_t pending |
| UART_Transport_HW_EventStatus_t | struct | uint32_t dropped |
| UART_Transport_HW_EventStatus_t | struct | bool overflow |
| UART_Transport_HW_Quiescence_t | struct | bool rx_quiet |
| UART_Transport_HW_Quiescence_t | struct | bool tx_quiet |
| UART_Transport_HW_Quiescence_t | struct | bool tx_wire_idle |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `UART_Transport_HW_MapPort` | `bsp_port` | `false`、`true` |
| `UART_Transport_HW_MapResult` | 無獨立設定列出 | `UART_TRANSPORT_OK`、`UART_TRANSPORT_BUSY`、`UART_TRANSPORT_TIMEOUT`、`UART_TRANSPORT_HARDWARE_ERROR` |
| `UART_Transport_HW_MapError` | `HAL_UART_ERROR_PE`、`HAL_UART_ERROR_FE`、`HAL_UART_ERROR_NE`、`HAL_UART_ERROR_ORE`、`HAL_UART_ERROR_DMA` | 依 API 契約／下層結果 |
| `resolve_port` | 無獨立設定列出 | `UART_TRANSPORT_INVALID_PORT`、`UART_TRANSPORT_NOT_AVAILABLE`、`UART_TRANSPORT_OK` |
| `UART_Transport_HW_IsAvailable` | 無獨立設定列出 | `UART_TRANSPORT_OK` |
| `UART_Transport_HW_StartRx` | `result`、`UART_TRANSPORT_OK`、`buffer`、`length`、`rx_mode`、`UART_TRANSPORT_MODE_DMA`、`UART_TRANSPORT_DMA_ALIGNMENT` | `UART_TRANSPORT_INTERNAL_ERROR`、`UART_TRANSPORT_INVALID_ARGUMENT` |
| `UART_Transport_HW_StartTx` | `result`、`UART_TRANSPORT_OK`、`buffer`、`length`、`tx_mode`、`UART_TRANSPORT_MODE_DMA`、`UART_TRANSPORT_DMA_ALIGNMENT` | `UART_TRANSPORT_INTERNAL_ERROR`、`UART_TRANSPORT_INVALID_ARGUMENT` |
| `UART_Transport_HW_AbortRx` | `result`、`UART_TRANSPORT_OK` | 依 API 契約／下層結果 |
| `UART_Transport_HW_AbortTx` | `result`、`UART_TRANSPORT_OK` | 依 API 契約／下層結果 |
| `UART_Transport_HW_GetState` | `result`、`UART_TRANSPORT_OK`、`state` | `UART_TRANSPORT_INVALID_ARGUMENT`、`UART_TRANSPORT_OK` |
| `UART_Transport_HW_GetError` | `result`、`UART_TRANSPORT_OK`、`errors` | `UART_TRANSPORT_INVALID_ARGUMENT`、`UART_TRANSPORT_OK` |
| `UART_Transport_HW_PopEvent` | `event` | `false` |
| `UART_Transport_HW_GetEventStatus` | `status` | `false`、`true` |
| `UART_Transport_HW_GetQuiescence` | `snapshot` | `false`、`true` |
| `UART_Transport_HW_GetTimeUs` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `UART_Transport_HW_ResetEvents` | 無獨立設定列出 | `false` |
| `UART_Transport_HW_CheckIrqIdle` | 無獨立設定列出 | `false` |
| `UART_Transport_HW_CheckRecoveryBarrier` | 無獨立設定列出 | `false` |
| `check_direction_barrier` | `pending`、`uart`、`Instance` | `false` |
| `UART_Transport_HW_CheckRxBarrier` | 無獨立設定列出 | `true` |
| `UART_Transport_HW_CheckTxBarrier` | 無獨立設定列出 | `false` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
