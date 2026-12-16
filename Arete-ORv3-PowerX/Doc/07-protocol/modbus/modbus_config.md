# modbus_config — 設計與實作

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

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| MODBUS_ADDRESS_BROADCAST | UINT8_C(0) |
| MODBUS_ADDRESS_MIN | UINT8_C(1) |
| MODBUS_ADDRESS_MAX | UINT8_C(247) |
| MODBUS_RTU_ADDRESS_SIZE | 1U |
| MODBUS_RTU_CRC_SIZE | 2U |
| MODBUS_PDU_MIN_SIZE | 1U |
| MODBUS_PDU_MAX_SIZE | 253U |
| MODBUS_RTU_MIN_ADU_SIZE | 4U |
| MODBUS_RTU_MAX_ADU_SIZE | 256U |
| MODBUS_RTU_MAX_DATA_SIZE | 252U |
| MODBUS_MAX_READ_REGISTERS | 125U |
| MODBUS_MAX_WRITE_REGISTERS | 123U |

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
