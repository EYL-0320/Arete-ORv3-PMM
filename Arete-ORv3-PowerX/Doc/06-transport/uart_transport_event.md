# uart_transport_event — 設計與實作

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
| UART_Transport_EventQueue_Reset | void | UART_Transport_EventQueue_t *queue | 重設狀態；不等同硬體復原 |
| UART_Transport_EventQueue_Push | bool | UART_Transport_EventQueue_t *queue, const UART_Transport_Event_t *event | 加入資料 |
| UART_Transport_EventQueue_Pop | bool | UART_Transport_EventQueue_t *queue, UART_Transport_Event_t *event | 取出資料 |
| UART_Transport_EventQueue_GetCount | size_t | const UART_Transport_EventQueue_t *queue | 取得狀態或資料 |
| UART_Transport_EventQueue_HasOverflow | bool | const UART_Transport_EventQueue_t *queue | 執行 HasOverflow 對應操作；依下列條件與回傳判定結果 |
| UART_Transport_EventQueue_GetDropped | uint32_t | const UART_Transport_EventQueue_t *queue | 取得狀態或資料 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| UART_Transport_EventType_t | enum | UART_TRANSPORT_EVENT_RX_IDLE = 0 |
| UART_Transport_EventType_t | enum | UART_TRANSPORT_EVENT_RX_TC |
| UART_Transport_EventType_t | enum | UART_TRANSPORT_EVENT_RX_HT |
| UART_Transport_EventType_t | enum | UART_TRANSPORT_EVENT_TX_COMPLETE |
| UART_Transport_EventType_t | enum | UART_TRANSPORT_EVENT_RX_ABORT_COMPLETE |
| UART_Transport_EventType_t | enum | UART_TRANSPORT_EVENT_TX_ABORT_COMPLETE |
| UART_Transport_EventType_t | enum | UART_TRANSPORT_EVENT_ERROR |
| UART_Transport_EventType_t | enum | UART_TRANSPORT_EVENT_RX_UNKNOWN |
| UART_Transport_EventType_t | enum | UART_TRANSPORT_EVENT_TYPE_COUNT |
| UART_Transport_Event_t | struct | UART_Transport_EventType_t type |
| UART_Transport_Event_t | struct | uint16_t rx_size |
| UART_Transport_Event_t | struct | uint32_t raw_error |
| UART_Transport_Event_t | struct | uint32_t timestamp_us |
| UART_Transport_EventQueue_t | struct | UART_Transport_Event_t entries[ UART_TRANSPORT_EVENT_QUEUE_DEPTH] |
| UART_Transport_EventQueue_t | struct | size_t head |
| UART_Transport_EventQueue_t | struct | size_t tail |
| UART_Transport_EventQueue_t | struct | size_t count |
| UART_Transport_EventQueue_t | struct | uint32_t dropped |
| UART_Transport_EventQueue_t | struct | bool overflow |

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| UART_TRANSPORT_EVENT_QUEUE_DEPTH | 16U |

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `valid_queue` | 無獨立設定列出 | `NULL`、`UART_TRANSPORT_EVENT_QUEUE_DEPTH` |
| `advance` | `index`、`UART_TRANSPORT_EVENT_QUEUE_DEPTH` | 依 API 契約／下層結果 |
| `record_drop` | `dropped`、`UINT32_MAX` | 依 API 契約／下層結果 |
| `UART_Transport_EventQueue_Reset` | `queue` | 依 API 契約／下層結果 |
| `UART_Transport_EventQueue_Push` | `event`、`type`、`UART_TRANSPORT_EVENT_TYPE_COUNT`、`overflow`、`count`、`UART_TRANSPORT_EVENT_QUEUE_DEPTH` | `false`、`true` |
| `UART_Transport_EventQueue_Pop` | `event`、`count`、`overflow` | `false`、`true` |
| `UART_Transport_EventQueue_GetCount` | 無獨立設定列出 | `0U` |
| `UART_Transport_EventQueue_HasOverflow` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `UART_Transport_EventQueue_GetDropped` | 無獨立設定列出 | `0U` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
