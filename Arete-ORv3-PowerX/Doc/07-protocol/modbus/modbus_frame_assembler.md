# modbus_frame_assembler — 設計與實作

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
| Modbus_FrameAssembler_Init | bool | Modbus_FrameAssembler_t *assembler, const Modbus_Timing_t *timing | 初始化 context 並檢查前置條件 |
| Modbus_FrameAssembler_PushByte | Modbus_Result_t | Modbus_FrameAssembler_t *assembler, uint8_t byte, uint32_t silence_us | 加入資料 |
| Modbus_FrameAssembler_NotifySilence | Modbus_Result_t | Modbus_FrameAssembler_t *assembler, uint32_t silence_us | 通知事件 |
| Modbus_FrameAssembler_Take | Modbus_Result_t | Modbus_FrameAssembler_t *assembler, uint8_t *output, size_t capacity, size_t *written | 執行 Take 對應操作；依下列條件與回傳判定結果 |
| Modbus_FrameAssembler_Invalidate | void | Modbus_FrameAssembler_t *assembler | 使目前操作失效 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Modbus_FrameAssembler_t | struct | Modbus_Timing_t timing |
| Modbus_FrameAssembler_t | struct | uint8_t active[MODBUS_RTU_MAX_ADU_SIZE] |
| Modbus_FrameAssembler_t | struct | uint8_t ready[MODBUS_RTU_MAX_ADU_SIZE] |
| Modbus_FrameAssembler_t | struct | size_t active_length |
| Modbus_FrameAssembler_t | struct | size_t ready_length |
| Modbus_FrameAssembler_t | struct | bool initialized |
| Modbus_FrameAssembler_t | struct | bool synchronized |
| Modbus_FrameAssembler_t | struct | bool dropping |
| Modbus_FrameAssembler_t | struct | bool fault |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `valid` | 無獨立設定列出 | `NULL` |
| `Modbus_FrameAssembler_Invalidate` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `Modbus_FrameAssembler_Init` | `assembler`、`timing`、`t15_us`、`t35_us` | `false`、`true` |
| `finish` | `dropping`、`length`、`result`、`MODBUS_OK`、`ready_length` | `MODBUS_NO_DATA`、`MODBUS_NO_SPACE`、`MODBUS_OK` |
| `Modbus_FrameAssembler_NotifySilence` | `fault`、`silence_us`、`timing` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_TRANSPORT_ERROR`、`MODBUS_NO_DATA` |
| `Modbus_FrameAssembler_PushByte` | `fault`、`timing`、`gap`、`MODBUS_GAP_FRAME_BOUNDARY`、`synchronized`、`MODBUS_GAP_INVALID`、`active_length`、`dropping`、`MODBUS_RTU_MAX_ADU_SIZE` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_TRANSPORT_ERROR`、`MODBUS_NO_DATA`、`MODBUS_INVALID_LENGTH`、`MODBUS_NO_SPACE`、`MODBUS_OK` |
| `Modbus_FrameAssembler_Take` | `output`、`written`、`fault`、`ready_length`、`capacity` | `MODBUS_INVALID_ARGUMENT`、`MODBUS_TRANSPORT_ERROR`、`MODBUS_NO_DATA`、`MODBUS_NO_SPACE`、`MODBUS_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
