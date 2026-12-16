# modbus_rx_adapter — 設計與實作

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
| Modbus_RxAdapter_Init | bool | Modbus_RxAdapter_t *adapter, Modbus_TransportBinding_t *binding, uint32_t first_sequence | 初始化 context 並檢查前置條件 |
| Modbus_RxAdapter_Accept | Modbus_Result_t | Modbus_RxAdapter_t *adapter, const Modbus_RxAdapterEvent_t *event | 執行 Accept 對應操作；依下列條件與回傳判定結果 |
| Modbus_RxAdapter_Invalidate | void | Modbus_RxAdapter_t *adapter | 使目前操作失效 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Modbus_RxAdapterEventType_t | enum | MODBUS_RX_ADAPTER_EVENT_BYTE = 0 |
| Modbus_RxAdapterEventType_t | enum | MODBUS_RX_ADAPTER_EVENT_SILENCE |
| Modbus_RxAdapterEventType_t | enum | MODBUS_RX_ADAPTER_EVENT_LOSS |
| Modbus_RxAdapterEvent_t | struct | UART_Transport_Port_t port |
| Modbus_RxAdapterEvent_t | struct | Modbus_RxAdapterEventType_t type |
| Modbus_RxAdapterEvent_t | struct | uint32_t sequence |
| Modbus_RxAdapterEvent_t | struct | uint32_t wire_silence_us |
| Modbus_RxAdapterEvent_t | struct | uint8_t byte |
| Modbus_RxAdapterEvent_t | struct | bool timing_valid |
| Modbus_RxAdapter_t | struct | Modbus_TransportBinding_t *binding |
| Modbus_RxAdapter_t | struct | uint32_t next_sequence |
| Modbus_RxAdapter_t | struct | bool initialized |
| Modbus_RxAdapter_t | struct | bool fault |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `Modbus_RxAdapter_Init` | `adapter`、`binding`、`initialized`、`state`、`MODBUS_BINDING_ENABLED` | `false`、`true` |
| `Modbus_RxAdapter_Invalidate` | `adapter`、`initialized` | `void` |
| `Modbus_RxAdapter_Accept` | `adapter`、`event`、`initialized`、`binding`、`fault`、`state`、`MODBUS_BINDING_ENABLED`、`port`、`sequence` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_TRANSPORT_ERROR` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
