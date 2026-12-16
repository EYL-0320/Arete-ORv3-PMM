# modbus_server — 設計與實作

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
| Modbus_Server_ParseRequest | Modbus_Result_t | uint8_t local_address, const uint8_t *frame, size_t length, Modbus_RegisterRequest_t *request | 執行 ParseRequest 對應操作；依下列條件與回傳判定結果 |
| Modbus_Server_BuildResponse | Modbus_Result_t | const Modbus_RegisterRequest_t *request, const uint16_t *values, size_t value_count, uint8_t *output, size_t capacity, size_t *written | 執行 BuildResponse 對應操作；依下列條件與回傳判定結果 |
| Modbus_Server_BuildException | Modbus_Result_t | uint8_t address, uint8_t function, Modbus_Exception_t exception, uint8_t *output, size_t capacity, size_t *written | 執行 BuildException 對應操作；依下列條件與回傳判定結果 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `write_be16` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `valid_exception` | 無獨立設定列出 | `true`、`false` |
| `Modbus_Server_ParseRequest` | `frame`、`request`、`local_address`、`MODBUS_ADDRESS_MIN`、`MODBUS_ADDRESS_MAX`、`result`、`MODBUS_OK`、`address` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_INVALID_ADDRESS`、`MODBUS_NO_DATA` |
| `Modbus_Server_BuildResponse` | `request`、`output`、`written`、`is_broadcast`、`address`、`MODBUS_ADDRESS_BROADCAST`、`MODBUS_ADDRESS_MAX`、`quantity`、`start_register` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_NO_DATA`、`MODBUS_INVALID_ADDRESS`、`MODBUS_UNSUPPORTED` |
| `Modbus_Server_BuildException` | `output`、`written`、`address`、`MODBUS_ADDRESS_BROADCAST`、`function`、`MODBUS_EXCEPTION_MASK` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_NO_DATA`、`MODBUS_INVALID_FUNCTION`、`MODBUS_EXCEPTION_MASK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
