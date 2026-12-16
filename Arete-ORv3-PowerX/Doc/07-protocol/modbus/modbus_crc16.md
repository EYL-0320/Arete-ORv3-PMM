# modbus_crc16 — 設計與實作

## 模組責任與設計原理

RTU CRC 初值 FFFF、反射多項式 A001，低位元組先傳。

RTU codec、CRC、function、client/server、frame assembler、binding 與 runtime 分離；CMake 明示未由 Application 啟用，硬體 timing provider 尚未合格。

## 執行流程

```mermaid
flowchart TD
 N0["初始化 CRC"]
 N1["逐 byte 更新"]
 N2["逐 bit 移位/XOR"]
 N3["輸出 CRC"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| Modbus_CRC16_Update | bool | uint16_t initial, const uint8_t *data, size_t length, uint16_t *crc | 執行 Update 對應操作；依下列條件與回傳判定結果 |
| Modbus_CRC16_Calculate | bool | const uint8_t *data, size_t length, uint16_t *crc | 計算結果 |
| Modbus_CRC16_Verify | bool | const uint8_t *frame, size_t length | 執行 Verify 對應操作；依下列條件與回傳判定結果 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| MODBUS_CRC16_INITIAL | UINT16_C(0xFFFF) |
| MODBUS_CRC16_POLYNOMIAL | UINT16_C(0xA001) |

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `Modbus_CRC16_Update` | `crc`、`data`、`length` | `false`、`true` |
| `Modbus_CRC16_Calculate` | 無獨立設定列出 | `MODBUS_CRC16_INITIAL` |
| `Modbus_CRC16_Verify` | `frame`、`length`、`MODBUS_RTU_MIN_ADU_SIZE`、`MODBUS_RTU_MAX_ADU_SIZE`、`MODBUS_RTU_CRC_SIZE` | `false` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

CRC 是傳輸錯誤檢查，不是身分驗證或加密。
