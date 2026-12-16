# bsp_uart_io — 設計與實作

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
| BSP_UART_IO_StartRx | HAL_StatusTypeDef | BSP_UART_Port_t port, uint8_t *buffer, size_t length | 啟動操作 |
| BSP_UART_IO_StartTx | HAL_StatusTypeDef | BSP_UART_Port_t port, const uint8_t *buffer, size_t length | 啟動操作 |
| BSP_UART_IO_AbortRx | HAL_StatusTypeDef | BSP_UART_Port_t port | 中止操作 |
| BSP_UART_IO_AbortTx | HAL_StatusTypeDef | BSP_UART_Port_t port | 中止操作 |
| BSP_UART_IO_GetState | HAL_StatusTypeDef | BSP_UART_Port_t port, HAL_UART_StateTypeDef *state | 取得狀態或資料 |
| BSP_UART_IO_GetError | HAL_StatusTypeDef | BSP_UART_Port_t port, uint32_t *error | 取得狀態或資料 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `valid_length` | 無獨立設定列出 | `0U`、`UINT16_MAX` |
| `dma_port` | 無獨立設定列出 | `BSP_UART_UPSTREAM_RS485`、`BSP_UART_DOWNSTREAM_RS485` |
| `valid_port` | 無獨立設定列出 | `BSP_UART_UPSTREAM_RS485`、`BSP_UART_DOWNSTREAM_RS485`、`BSP_UART_DAISY_CHAIN` |
| `BSP_UART_IO_StartRx` | `buffer`、`handle`、`hdmarx`、`Mode`、`DMA_NORMAL` | `HAL_ERROR` |
| `BSP_UART_IO_StartTx` | `buffer`、`handle`、`hdmatx`、`Mode`、`DMA_NORMAL` | `HAL_ERROR` |
| `BSP_UART_IO_AbortRx` | `handle` | `HAL_ERROR` |
| `BSP_UART_IO_AbortTx` | `handle` | `HAL_ERROR` |
| `BSP_UART_IO_GetState` | `state`、`handle` | `HAL_ERROR`、`HAL_OK` |
| `BSP_UART_IO_GetError` | `error`、`handle` | `HAL_ERROR`、`HAL_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
