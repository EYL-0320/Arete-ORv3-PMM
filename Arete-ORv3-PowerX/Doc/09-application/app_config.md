# app_config — 設計與實作

## 模組責任與設計原理

初始化 Transport 與 Device Manager；主迴圈先服務 BSP，再處理 Transport，最後執行 Device Manager。未自動啟動 UART。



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
| APP_CONFIG_H | /* Firmware Version */ |
| APP_VERSION_MAJOR | 0U |
| APP_VERSION_MINOR | 1U |
| APP_VERSION_PATCH | 0U |
| APP_MAX_MODULES | 6U |
| APP_MODULE_BASE_ADDRESS | 0x80U |
| APP_PROCESS_INTERVAL_MS | 10U |

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
