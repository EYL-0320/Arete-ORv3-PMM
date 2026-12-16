# modbus_timing — 設計與實作

## 模組責任與設計原理

高於 19200 baud 採固定 t1.5/t3.5，低速依字元位元數向上取整；使用 unsigned elapsed。

RTU codec、CRC、function、client/server、frame assembler、binding 與 runtime 分離；CMake 明示未由 Application 啟用，硬體 timing provider 尚未合格。

## 執行流程

```mermaid
flowchart TD
 N0["驗證設定"]
 N1["計算間隔"]
 N2["比較 elapsed"]
 N3["分類 gap"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| Modbus_Timing_Get | bool | uint32_t baud_rate, uint8_t data_bits, uint8_t parity_bits, uint8_t stop_bits, Modbus_Timing_t *timing | 取得狀態或資料 |
| Modbus_Timing_ElapsedUs | uint32_t | uint32_t start_us, uint32_t now_us | 執行 ElapsedUs 對應操作；依下列條件與回傳判定結果 |
| Modbus_Timing_ClassifyGap | bool | const Modbus_Timing_t *timing, uint32_t silence_us, Modbus_Gap_t *gap | 執行 ClassifyGap 對應操作；依下列條件與回傳判定結果 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Modbus_Timing_t | struct | uint32_t t15_us |
| Modbus_Timing_t | struct | uint32_t t35_us |
| Modbus_Gap_t | enum | MODBUS_GAP_CONTIGUOUS = 0 |
| Modbus_Gap_t | enum | MODBUS_GAP_INVALID |
| Modbus_Gap_t | enum | MODBUS_GAP_FRAME_BOUNDARY |

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| MODBUS_RTU_FIXED_BAUD_THRESHOLD | UINT32_C(19200) |
| MODBUS_RTU_FIXED_T15_US | UINT32_C(750) |
| MODBUS_RTU_FIXED_T35_US | UINT32_C(1750) |

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `Modbus_Timing_Get` | `timing`、`baud_rate`、`data_bits`、`parity_bits`、`stop_bits`、`MODBUS_RTU_FIXED_BAUD_THRESHOLD`、`t15`、`t35`、`UINT32_MAX` | `false`、`true` |
| `Modbus_Timing_ElapsedUs` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `Modbus_Timing_ClassifyGap` | `timing`、`gap`、`t15_us`、`t35_us`、`silence_us` | `false`、`true` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

HAL IDLE 不等於 RTU t3.5；需要合格線上時間來源。
