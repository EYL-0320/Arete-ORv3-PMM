# app_main — 設計與實作

## 模組責任與設計原理

Main Loop 先 BSP，再 Transport，最後以 HAL tick 驅動 Device Manager。

初始化 Transport 與 Device Manager；主迴圈先服務 BSP，再處理 Transport，最後執行 Device Manager。未自動啟動 UART。

## 執行流程

```mermaid
flowchart TD
 N0["初始化"]
 N1["BSP process"]
 N2["Transport process"]
 N3["Device Manager process"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| App_Init | void | void | 初始化 context 並檢查前置條件 |
| App_Process | void | void | 推進非同步處理與狀態 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| APP_MAIN_H | #ifdef __cplusplus |

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `App_Init` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `App_Process` | `APP_PROCESS_INTERVAL_MS` | 依 API 契約／下層結果 |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

Modbus/Daisy 編譯納入不代表 runtime 啟動；尚無正式 PSU driver。
