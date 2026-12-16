# device_config — 設計與實作

## 模組責任與設計原理

靜態裝置管理與 callback 生命週期；context 必須由呼叫者維持有效，不應把暫時 stack 物件註冊為長期裝置。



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
| DEVICE_CONFIG_H | #define DEVICE_MANAGER_MAX_DEVICES    16U |

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
