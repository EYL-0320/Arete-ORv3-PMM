# modbus_client — 設計與實作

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
| Modbus_Client_Init | void | Modbus_Client_t *client | 初始化 context 並檢查前置條件 |
| Modbus_Client_Begin | Modbus_Result_t | Modbus_Client_t *client, uint8_t address, uint8_t function, uint16_t start_register, uint16_t quantity, const uint16_t *values, uint32_t timeout_us, uint8_t *output, size_t capacity, size_t *written | 建立操作並登記交易狀態 |
| Modbus_Client_NotifyTxComplete | Modbus_Result_t | Modbus_Client_t *client, uint32_t now_us | 通知事件 |
| Modbus_Client_AcceptResponse | Modbus_Result_t | Modbus_Client_t *client, const uint8_t *frame, size_t length, uint32_t now_us | 驗證並接收回應 |
| Modbus_Client_Process | Modbus_Result_t | Modbus_Client_t *client, uint32_t now_us | 推進非同步處理與狀態 |
| Modbus_Client_NotifyTransportError | Modbus_Result_t | Modbus_Client_t *client | 通知事件 |
| Modbus_Client_Reset | Modbus_Result_t | Modbus_Client_t *client | 重設狀態；不等同硬體復原 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Modbus_ClientState_t | enum | MODBUS_CLIENT_IDLE = 0 |
| Modbus_ClientState_t | enum | MODBUS_CLIENT_WAIT_TX_COMPLETE |
| Modbus_ClientState_t | enum | MODBUS_CLIENT_WAIT_RESPONSE |
| Modbus_ClientState_t | enum | MODBUS_CLIENT_COMPLETE |
| Modbus_ClientState_t | enum | MODBUS_CLIENT_FAILED |
| Modbus_Client_t | struct | Modbus_ClientState_t state |
| Modbus_Client_t | struct | Modbus_Result_t result |
| Modbus_Client_t | struct | uint8_t address |
| Modbus_Client_t | struct | uint8_t function |
| Modbus_Client_t | struct | uint16_t start_register |
| Modbus_Client_t | struct | uint16_t quantity |
| Modbus_Client_t | struct | uint16_t single_value |
| Modbus_Client_t | struct | uint32_t started_us |
| Modbus_Client_t | struct | uint32_t timeout_us |
| Modbus_Client_t | struct | uint8_t exception_code |
| Modbus_Client_t | struct | uint16_t values[MODBUS_MAX_READ_REGISTERS] |
| Modbus_Client_t | struct | size_t value_count |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `write_be16` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `read_be16` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `active` | 無獨立設定列出 | `MODBUS_CLIENT_WAIT_TX_COMPLETE`、`MODBUS_CLIENT_WAIT_RESPONSE` |
| `fail` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `Modbus_Client_Init` | `client` | 依 API 契約／下層結果 |
| `Modbus_Client_Begin` | `client`、`output`、`written`、`timeout_us`、`INT32_MAX`、`state`、`MODBUS_CLIENT_IDLE`、`address`、`MODBUS_ADDRESS_MIN` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_BUSY`、`MODBUS_INVALID_ADDRESS`、`MODBUS_UNSUPPORTED`、`MODBUS_OK` |
| `Modbus_Client_NotifyTxComplete` | `client`、`state`、`MODBUS_CLIENT_WAIT_TX_COMPLETE` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_INVALID_STATE`、`MODBUS_OK` |
| `Modbus_Client_Process` | `client`、`state`、`MODBUS_CLIENT_WAIT_RESPONSE`、`started_us`、`timeout_us` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_TIMEOUT` |
| `Modbus_Client_AcceptResponse` | `client`、`frame`、`state`、`MODBUS_CLIENT_WAIT_RESPONSE`、`MODBUS_TIMEOUT`、`result`、`MODBUS_OK`、`address`、`function` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_INVALID_STATE`、`MODBUS_TIMEOUT`、`MODBUS_INVALID_ADDRESS`、`MODBUS_INVALID_FUNCTION`、`MODBUS_EXCEPTION`、`MODBUS_INVALID_LENGTH`、`MODBUS_OK` |
| `Modbus_Client_NotifyTransportError` | `client` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_INVALID_STATE`、`MODBUS_TRANSPORT_ERROR` |
| `Modbus_Client_Reset` | `client` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_BUSY`、`MODBUS_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
