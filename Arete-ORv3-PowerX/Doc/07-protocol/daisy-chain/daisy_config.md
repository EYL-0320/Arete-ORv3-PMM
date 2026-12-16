# daisy_config — 設計與實作

## 模組責任與設計原理

A track identity qualification 與 B track candidate allocation 分離；只做協定獨立模型，禁止自動 TX，候選位址不是正式有效位址。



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
| DAISY_CONFIG_H | /* |
| DAISY_UART_BAUD_RATE | (9600U) |
| DAISY_SHELF_ID_PSU | (0U) |
| DAISY_SHELF_ID_BBU | (1U) |
| DAISY_SHELF_ID_MAX | (7U) |
| DAISY_WIRE_PROTOCOL_APPROVED | (0U) |
| DAISY_AUTOMATIC_TX_ENABLED | (0U) |

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
