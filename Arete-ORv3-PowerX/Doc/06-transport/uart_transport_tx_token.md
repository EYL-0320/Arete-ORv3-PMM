# uart_transport_tx_token — 設計與實作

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
| UART_Transport_TxToken_Init | void | UART_Transport_TxTokenTracker_t *tracker | 初始化 context 並檢查前置條件 |
| UART_Transport_TxToken_Begin | bool | UART_Transport_TxTokenTracker_t *tracker, UART_Transport_TxToken_t *token | 建立操作並登記交易狀態 |
| UART_Transport_TxToken_Complete | bool | UART_Transport_TxTokenTracker_t *tracker, UART_Transport_TxToken_t token, uint32_t timestamp_us | 執行 Complete 對應操作；依下列條件與回傳判定結果 |
| UART_Transport_TxToken_Fail | bool | UART_Transport_TxTokenTracker_t *tracker, UART_Transport_TxToken_t token, uint32_t timestamp_us | 執行 Fail 對應操作；依下列條件與回傳判定結果 |
| UART_Transport_TxToken_Get | bool | const UART_Transport_TxTokenTracker_t *tracker, UART_Transport_TxToken_t token, UART_Transport_TxTokenResult_t *result | 取得狀態或資料 |
| UART_Transport_TxToken_Release | bool | UART_Transport_TxTokenTracker_t *tracker, UART_Transport_TxToken_t token | 執行 Release 對應操作；依下列條件與回傳判定結果 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| UART_Transport_TxTokenState_t | enum | UART_TRANSPORT_TX_TOKEN_IDLE = 0 |
| UART_Transport_TxTokenState_t | enum | UART_TRANSPORT_TX_TOKEN_PENDING |
| UART_Transport_TxTokenState_t | enum | UART_TRANSPORT_TX_TOKEN_COMPLETE |
| UART_Transport_TxTokenState_t | enum | UART_TRANSPORT_TX_TOKEN_FAILED |
| UART_Transport_TxTokenResult_t | struct | UART_Transport_TxToken_t token |
| UART_Transport_TxTokenResult_t | struct | UART_Transport_TxTokenState_t state |
| UART_Transport_TxTokenResult_t | struct | uint32_t timestamp_us |
| UART_Transport_TxTokenTracker_t | struct | UART_Transport_TxToken_t sequence |
| UART_Transport_TxTokenTracker_t | struct | UART_Transport_TxTokenResult_t current |

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| UART_TRANSPORT_TX_TOKEN_INVALID | UINT64_C(0) |

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `matches` | 無獨立設定列出 | `NULL`、`UART_TRANSPORT_TX_TOKEN_INVALID`、`UART_TRANSPORT_TX_TOKEN_IDLE` |
| `UART_Transport_TxToken_Init` | `tracker` | `void` |
| `UART_Transport_TxToken_Begin` | `tracker`、`token`、`current`、`state`、`UART_TRANSPORT_TX_TOKEN_IDLE`、`sequence`、`UINT64_MAX` | `false`、`true` |
| `finish` | `current`、`state`、`UART_TRANSPORT_TX_TOKEN_PENDING` | `false`、`true` |
| `UART_Transport_TxToken_Complete` | 無獨立設定列出 | `UART_TRANSPORT_TX_TOKEN_COMPLETE` |
| `UART_Transport_TxToken_Fail` | 無獨立設定列出 | `UART_TRANSPORT_TX_TOKEN_FAILED` |
| `UART_Transport_TxToken_Get` | `result` | `false`、`true` |
| `UART_Transport_TxToken_Release` | `current`、`state`、`UART_TRANSPORT_TX_TOKEN_COMPLETE`、`UART_TRANSPORT_TX_TOKEN_FAILED` | `false`、`true` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
