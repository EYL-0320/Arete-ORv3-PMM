# modbus_tx_guard — 設計與實作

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
| Modbus_TxGuard_Init | void | Modbus_TxGuard_t *guard | 初始化 context 並檢查前置條件 |
| Modbus_TxGuard_Begin | Modbus_Result_t | Modbus_TxGuard_t *guard, UART_Transport_TxToken_t token, uint32_t now_us, uint32_t timeout_us | 建立操作並登記交易狀態 |
| Modbus_TxGuard_Complete | Modbus_Result_t | Modbus_TxGuard_t *guard, UART_Transport_TxToken_t token, uint32_t completed_us | 執行 Complete 對應操作；依下列條件與回傳判定結果 |
| Modbus_TxGuard_Process | Modbus_Result_t | Modbus_TxGuard_t *guard, uint32_t now_us | 推進非同步處理與狀態 |
| Modbus_TxGuard_Invalidate | void | Modbus_TxGuard_t *guard | 使目前操作失效 |
| Modbus_TxGuard_Reset | Modbus_Result_t | Modbus_TxGuard_t *guard, bool quiescent, bool stale_data_isolated | 重設狀態；不等同硬體復原 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Modbus_TxGuardState_t | enum | MODBUS_TX_GUARD_IDLE = 0 |
| Modbus_TxGuardState_t | enum | MODBUS_TX_GUARD_WAIT |
| Modbus_TxGuardState_t | enum | MODBUS_TX_GUARD_COMPLETE |
| Modbus_TxGuardState_t | enum | MODBUS_TX_GUARD_QUARANTINED |
| Modbus_TxGuard_t | struct | Modbus_TxGuardState_t state |
| Modbus_TxGuard_t | struct | UART_Transport_TxToken_t token |
| Modbus_TxGuard_t | struct | uint32_t started_us |
| Modbus_TxGuard_t | struct | uint32_t timeout_us |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `Modbus_TxGuard_Init` | `guard` | 依 API 契約／下層結果 |
| `Modbus_TxGuard_Invalidate` | `guard` | 依 API 契約／下層結果 |
| `Modbus_TxGuard_Begin` | `guard`、`token`、`timeout_us`、`INT32_MAX`、`state`、`MODBUS_TX_GUARD_IDLE` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_BUSY`、`MODBUS_OK` |
| `Modbus_TxGuard_Process` | `guard`、`started_us`、`timeout_us` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_NO_DATA`、`MODBUS_OK`、`MODBUS_TRANSPORT_ERROR`、`MODBUS_TIMEOUT`、`MODBUS_BUSY`、`MODBUS_INVALID_STATE` |
| `Modbus_TxGuard_Complete` | `guard`、`state`、`MODBUS_TX_GUARD_WAIT`、`token`、`result`、`MODBUS_BUSY` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_INVALID_STATE`、`MODBUS_TRANSPORT_ERROR`、`MODBUS_OK` |
| `Modbus_TxGuard_Reset` | `guard`、`state`、`MODBUS_TX_GUARD_WAIT` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_BUSY`、`MODBUS_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
