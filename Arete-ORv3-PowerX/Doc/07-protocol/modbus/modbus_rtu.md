# modbus_rtu — 設計與實作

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
| Modbus_RTU_Encode | Modbus_Result_t | uint8_t address, uint8_t function, const uint8_t *data, size_t data_length, uint8_t *output, size_t capacity, size_t *written | 編碼輸出 |
| Modbus_RTU_Decode | Modbus_Result_t | const uint8_t *frame, size_t length, Modbus_RTU_FrameView_t *view | 解碼輸入 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Modbus_RTU_FrameView_t | struct | uint8_t address |
| Modbus_RTU_FrameView_t | struct | uint8_t function |
| Modbus_RTU_FrameView_t | struct | const uint8_t *data |
| Modbus_RTU_FrameView_t | struct | size_t data_length |
| Modbus_RTU_FrameView_t | struct | bool is_broadcast |
| Modbus_RTU_FrameView_t | struct | bool is_exception |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `validate_fields` | `address`、`MODBUS_ADDRESS_MAX`、`function`、`MODBUS_EXCEPTION_MASK`、`data_length`、`MODBUS_RTU_MAX_DATA_SIZE`、`MODBUS_ADDRESS_BROADCAST` | `MODBUS_INVALID_ADDRESS`、`MODBUS_INVALID_FUNCTION`、`MODBUS_INVALID_LENGTH`、`MODBUS_OK` |
| `Modbus_RTU_Encode` | `output`、`written`、`data`、`data_length`、`result`、`MODBUS_OK`、`capacity` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_NO_SPACE`、`MODBUS_OK` |
| `Modbus_RTU_Decode` | `frame`、`view`、`length`、`MODBUS_RTU_MIN_ADU_SIZE`、`MODBUS_RTU_MAX_ADU_SIZE`、`result`、`MODBUS_OK` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_INVALID_LENGTH`、`MODBUS_INVALID_CRC`、`MODBUS_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
