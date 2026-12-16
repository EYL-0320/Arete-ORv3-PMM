# modbus_transport_binding — 設計與實作

## 模組責任與設計原理

RTU codec、CRC、function、client/server、frame assembler、binding 與 runtime 分離；CMake 明示未由 Application 啟用，硬體 timing provider 尚未合格。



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
| Modbus_TransportBinding_Init | bool | Modbus_TransportBinding_t *binding, UART_Transport_Port_t port, const Modbus_Timing_t *timing | 初始化 context 並檢查前置條件 |
| Modbus_TransportBinding_Enable | Modbus_Result_t | Modbus_TransportBinding_t *binding, const Modbus_BindingCapabilities_t *capabilities | 執行 Enable 對應操作；依下列條件與回傳判定結果 |
| Modbus_TransportBinding_PushRxByte | Modbus_Result_t | Modbus_TransportBinding_t *binding, uint8_t byte, uint32_t wire_silence_us | 加入資料 |
| Modbus_TransportBinding_NotifySilence | Modbus_Result_t | Modbus_TransportBinding_t *binding, uint32_t wire_silence_us | 通知事件 |
| Modbus_TransportBinding_TakeFrame | Modbus_Result_t | Modbus_TransportBinding_t *binding, uint8_t *output, size_t capacity, size_t *written | 執行 TakeFrame 對應操作；依下列條件與回傳判定結果 |
| Modbus_TransportBinding_BeginTx | Modbus_Result_t | Modbus_TransportBinding_t *binding, UART_Transport_TxToken_t token, uint32_t now_us, uint32_t timeout_us | 建立操作並登記交易狀態 |
| Modbus_TransportBinding_CompleteTx | Modbus_Result_t | Modbus_TransportBinding_t *binding, UART_Transport_TxToken_t token, uint32_t completed_us | 確認 TX 完成事件 |
| Modbus_TransportBinding_Process | Modbus_Result_t | Modbus_TransportBinding_t *binding, uint32_t now_us | 推進非同步處理與狀態 |
| Modbus_TransportBinding_ResetTx | Modbus_Result_t | Modbus_TransportBinding_t *binding, bool quiescent, bool stale_data_isolated | 重設狀態；不等同硬體復原 |
| Modbus_TransportBinding_Invalidate | void | Modbus_TransportBinding_t *binding | 使目前操作失效 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Modbus_BindingState_t | enum | MODBUS_BINDING_DISABLED = 0 |
| Modbus_BindingState_t | enum | MODBUS_BINDING_ENABLED |
| Modbus_BindingState_t | enum | MODBUS_BINDING_FAULT |
| Modbus_BindingCapabilities_t | struct | bool rx_wire_timing |
| Modbus_BindingCapabilities_t | struct | bool tx_completion_token |
| Modbus_BindingCapabilities_t | struct | bool tx_completion_timestamp |
| Modbus_BindingCapabilities_t | struct | bool exclusive_port_owner |
| Modbus_TransportBinding_t | struct | UART_Transport_Port_t port |
| Modbus_TransportBinding_t | struct | Modbus_BindingState_t state |
| Modbus_TransportBinding_t | struct | Modbus_FrameAssembler_t assembler |
| Modbus_TransportBinding_t | struct | Modbus_TxGuard_t tx_guard |
| Modbus_TransportBinding_t | struct | UART_Transport_TxToken_t last_token |
| Modbus_TransportBinding_t | struct | bool initialized |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `valid` | 無獨立設定列出 | `NULL` |
| `require_enabled` | `state`、`MODBUS_BINDING_FAULT`、`MODBUS_BINDING_ENABLED` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_TRANSPORT_ERROR`、`MODBUS_INVALID_STATE`、`MODBUS_OK` |
| `Modbus_TransportBinding_Init` | `binding`、`timing`、`t15_us`、`t35_us`、`port`、`UART_TRANSPORT_PORT_UPSTREAM_RS485`、`UART_TRANSPORT_PORT_DOWNSTREAM_RS485`、`assembler` | `false`、`true` |
| `Modbus_TransportBinding_Enable` | `capabilities`、`state`、`MODBUS_BINDING_DISABLED`、`rx_wire_timing`、`tx_completion_token`、`tx_completion_timestamp`、`exclusive_port_owner` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_INVALID_STATE`、`MODBUS_UNSUPPORTED`、`MODBUS_OK` |
| `Modbus_TransportBinding_Invalidate` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `check_rx_result` | `assembler`、`result`、`MODBUS_TRANSPORT_ERROR` | 依 API 契約／下層結果 |
| `Modbus_TransportBinding_PushRxByte` | `state`、`MODBUS_OK` | 依 API 契約／下層結果 |
| `Modbus_TransportBinding_NotifySilence` | `state`、`MODBUS_OK` | 依 API 契約／下層結果 |
| `Modbus_TransportBinding_TakeFrame` | `state`、`MODBUS_OK` | 依 API 契約／下層結果 |
| `Modbus_TransportBinding_BeginTx` | `state`、`MODBUS_OK`、`token`、`last_token`、`result` | `MODBUS_INVALID_ARGUMENT` |
| `Modbus_TransportBinding_CompleteTx` | `state`、`MODBUS_OK`、`result` | 依 API 契約／下層結果 |
| `Modbus_TransportBinding_Process` | `state`、`MODBUS_OK`、`tx_guard`、`MODBUS_TX_GUARD_QUARANTINED` | 依 API 契約／下層結果 |
| `Modbus_TransportBinding_ResetTx` | `state`、`MODBUS_OK` | 依 API 契約／下層結果 |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
