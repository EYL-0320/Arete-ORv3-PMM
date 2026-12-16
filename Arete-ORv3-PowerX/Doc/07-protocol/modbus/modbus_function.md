# modbus_function — 設計與實作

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
| Modbus_Function_ParseRequest | Modbus_Result_t | const Modbus_RTU_FrameView_t *frame, Modbus_RegisterRequest_t *request | 執行 ParseRequest 對應操作；依下列條件與回傳判定結果 |
| Modbus_Function_GetWriteValue | Modbus_Result_t | const Modbus_RegisterRequest_t *request, size_t index, uint16_t *value | 取得狀態或資料 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Modbus_RegisterRequest_t | struct | uint8_t address |
| Modbus_RegisterRequest_t | struct | uint8_t function |
| Modbus_RegisterRequest_t | struct | uint16_t start_register |
| Modbus_RegisterRequest_t | struct | uint16_t quantity |
| Modbus_RegisterRequest_t | struct | uint16_t single_value |
| Modbus_RegisterRequest_t | struct | const uint8_t *register_data |
| Modbus_RegisterRequest_t | struct | size_t register_data_length |
| Modbus_RegisterRequest_t | struct | bool is_broadcast |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `read_be16` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `valid_range` | 無獨立設定列出 | `0U`、`UINT32_C` |
| `Modbus_Function_ParseRequest` | `frame`、`request`、`data`、`data_length`、`address`、`MODBUS_ADDRESS_MAX`、`is_broadcast`、`MODBUS_ADDRESS_BROADCAST`、`is_exception` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_INVALID_ADDRESS`、`MODBUS_INVALID_FUNCTION`、`MODBUS_INVALID_LENGTH`、`MODBUS_UNSUPPORTED`、`MODBUS_OK` |
| `Modbus_Function_GetWriteValue` | `request`、`value`、`function`、`MODBUS_FC_WRITE_SINGLE_REGISTER`、`quantity`、`index`、`MODBUS_FC_WRITE_MULTIPLE_REGISTERS`、`register_data`、`MODBUS_MAX_WRITE_REGISTERS` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_OK`、`MODBUS_INVALID_FUNCTION` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
