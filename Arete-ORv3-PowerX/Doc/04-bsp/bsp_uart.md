# bsp_uart — 設計與實作

## 模組責任與設計原理

隔離 HAL 與上層；硬體資源以 CubeMX 和 MSP 為準。非同步事件、abort 與 quiescence 必須分開檢查。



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
| BSP_UART_Init | bool | void | 初始化 context 並檢查前置條件 |
| BSP_UART_IsAvailable | bool | BSP_UART_Port_t port | 判斷條件 |
| BSP_UART_GetPort | BSP_UART_Port_t | const UART_HandleTypeDef *handle | 取得狀態或資料 |
| BSP_UART_GetBaudRate | uint32_t | BSP_UART_Port_t port | 取得狀態或資料 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| BSP_UART_Port_t | enum | BSP_UART_UPSTREAM_RS485 = 0 |
| BSP_UART_Port_t | enum | BSP_UART_DOWNSTREAM_RS485 |
| BSP_UART_Port_t | enum | BSP_UART_DAISY_CHAIN |
| BSP_UART_Port_t | enum | BSP_UART_PORT_COUNT |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `BSP_UART_Init` | `BSP_UART_UPSTREAM_RS485`、`BSP_UART_DOWNSTREAM_RS485`、`BSP_UART_DAISY_CHAIN`、`Instance` | `false`、`true` |
| `BSP_UART_IsAvailable` | `handle`、`Instance`、`Init`、`BaudRate`、`HAL_UART_STATE_RESET` | `false`、`true` |
| `BSP_UART_GetPort` | `handle` | `BSP_UART_PORT_COUNT` |
| `BSP_UART_GetBaudRate` | `handle` | `0U` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
