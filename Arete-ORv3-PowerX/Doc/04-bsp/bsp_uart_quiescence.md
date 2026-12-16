# bsp_uart_quiescence — 設計與實作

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
| BSP_UART_Quiescence_Get | bool | BSP_UART_Port_t port, BSP_UART_Quiescence_t *snapshot | 取得狀態或資料 |
| BSP_UART_Quiescence_GetTimeUs | uint32_t | void | 取得狀態或資料 |
| BSP_UART_Quiescence_CheckIrqIdle | bool | BSP_UART_Port_t port | 執行 CheckIrqIdle 對應操作；依下列條件與回傳判定結果 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| BSP_UART_Quiescence_t | struct | bool rx_quiet |
| BSP_UART_Quiescence_t | struct | bool tx_quiet |
| BSP_UART_Quiescence_t | struct | bool tx_wire_idle |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `valid_port` | 無獨立設定列出 | `BSP_UART_UPSTREAM_RS485`、`BSP_UART_DOWNSTREAM_RS485`、`BSP_UART_DAISY_CHAIN` |
| `dma_port` | 無獨立設定列出 | `BSP_UART_UPSTREAM_RS485`、`BSP_UART_DOWNSTREAM_RS485` |
| `dma_quiet` | `dma`、`Instance` | `false`、`DMA_NORMAL`、`HAL_DMA_STATE_READY`、`CCR`、`DMA_CCR_EN`、`0U` |
| `BSP_UART_Quiescence_Get` | `snapshot`、`uart`、`Instance` | `false`、`true` |
| `BSP_UART_Quiescence_GetTimeUs` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `irq_is_idle` | 無獨立設定列出 | `0U` |
| `BSP_UART_Quiescence_CheckIrqIdle` | 無獨立設定列出 | `false` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
