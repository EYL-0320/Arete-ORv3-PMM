# uart_transport_timeout — 設計與實作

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
| UART_Transport_Timeout_GetTxUs | bool | UART_Transport_Port_t port, size_t length, uint32_t *timeout_us | 取得狀態或資料 |
| UART_Transport_Deadline_Start | bool | UART_Transport_Deadline_t *deadline, uint32_t now_us, uint32_t duration_us | 啟動操作 |
| UART_Transport_Deadline_Stop | void | UART_Transport_Deadline_t *deadline | 停止操作 |
| UART_Transport_Deadline_IsExpired | bool | const UART_Transport_Deadline_t *deadline, uint32_t now_us | 判斷條件 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| UART_Transport_Deadline_t | struct | uint32_t start_us |
| UART_Transport_Deadline_t | struct | uint32_t duration_us |
| UART_Transport_Deadline_t | struct | bool active |

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| UART_TRANSPORT_ABORT_TIMEOUT_US | UINT32_C(100000) |
| UART_TRANSPORT_TX_MARGIN_US | UINT32_C(20000) |
| UART_TRANSPORT_TX_MIN_TIMEOUT_US | UINT32_C(20000) |

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `UART_Transport_Timeout_GetTxUs` | `timeout_us`、`length`、`baud_rate`、`UINT16_MAX`、`parity`、`UART_TRANSPORT_PARITY_NONE`、`duration`、`UART_TRANSPORT_TX_MIN_TIMEOUT_US`、`INT32_MAX` | `false`、`true` |
| `UART_Transport_Deadline_Start` | `deadline`、`duration_us`、`INT32_MAX` | `false`、`true` |
| `UART_Transport_Deadline_Stop` | `deadline` | 依 API 契約／下層結果 |
| `UART_Transport_Deadline_IsExpired` | `deadline`、`active` | `false` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
