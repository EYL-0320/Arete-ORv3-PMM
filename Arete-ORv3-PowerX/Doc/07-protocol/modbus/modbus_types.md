# modbus_types — 設計與實作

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

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Modbus_Result_t | enum | MODBUS_OK = 0 |
| Modbus_Result_t | enum | MODBUS_INVALID_ARGUMENT |
| Modbus_Result_t | enum | MODBUS_INVALID_ADDRESS |
| Modbus_Result_t | enum | MODBUS_INVALID_FUNCTION |
| Modbus_Result_t | enum | MODBUS_INVALID_LENGTH |
| Modbus_Result_t | enum | MODBUS_INVALID_CRC |
| Modbus_Result_t | enum | MODBUS_NO_SPACE |
| Modbus_Result_t | enum | MODBUS_NO_DATA |
| Modbus_Result_t | enum | MODBUS_BUSY |
| Modbus_Result_t | enum | MODBUS_TIMEOUT |
| Modbus_Result_t | enum | MODBUS_EXCEPTION |
| Modbus_Result_t | enum | MODBUS_TRANSPORT_ERROR |
| Modbus_Result_t | enum | MODBUS_INVALID_STATE |
| Modbus_Result_t | enum | MODBUS_UNSUPPORTED |
| Modbus_Exception_t | enum | MODBUS_EXCEPTION_NONE = 0x00 |
| Modbus_Exception_t | enum | MODBUS_EXCEPTION_ILLEGAL_FUNCTION = 0x01 |
| Modbus_Exception_t | enum | MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS = 0x02 |
| Modbus_Exception_t | enum | MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE = 0x03 |
| Modbus_Exception_t | enum | MODBUS_EXCEPTION_SERVER_FAILURE = 0x04 |
| Modbus_Exception_t | enum | MODBUS_EXCEPTION_ACKNOWLEDGE = 0x05 |
| Modbus_Exception_t | enum | MODBUS_EXCEPTION_SERVER_BUSY = 0x06 |
| Modbus_Exception_t | enum | MODBUS_EXCEPTION_MEMORY_PARITY = 0x08 |
| Modbus_Exception_t | enum | MODBUS_EXCEPTION_GATEWAY_PATH = 0x0A |
| Modbus_Exception_t | enum | MODBUS_EXCEPTION_GATEWAY_TARGET = 0x0B |

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| MODBUS_FC_READ_HOLDING_REGISTERS | UINT8_C(0x03) |
| MODBUS_FC_WRITE_SINGLE_REGISTER | UINT8_C(0x06) |
| MODBUS_FC_DIAGNOSTICS | UINT8_C(0x08) |
| MODBUS_FC_WRITE_MULTIPLE_REGISTERS | UINT8_C(0x10) |
| MODBUS_FC_READ_FILE_RECORD | UINT8_C(0x14) |
| MODBUS_FC_WRITE_FILE_RECORD | UINT8_C(0x15) |
| MODBUS_EXCEPTION_MASK | UINT8_C(0x80) |

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
