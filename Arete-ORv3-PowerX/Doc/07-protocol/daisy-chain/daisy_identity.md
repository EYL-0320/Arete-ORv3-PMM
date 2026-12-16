# daisy_identity — 設計與實作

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

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| Daisy_Identity_DecodeShelfType | Daisy_Status_t | uint8_t raw_shelf_id, Daisy_ShelfType_t *shelf_type | 解碼輸入 |
| Daisy_Identity_DecodeNodeRole | Daisy_NodeRole_t | bool a2_high | 解碼輸入 |
| Daisy_Identity_Evaluate | Daisy_Status_t | uint8_t raw_shelf_id, bool a2_high, Daisy_Identity_t *identity | 執行 Evaluate 對應操作；依下列條件與回傳判定結果 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `Daisy_Identity_DecodeShelfType` | `shelf_type`、`raw_shelf_id`、`DAISY_SHELF_ID_MAX` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK`、`DAISY_STATUS_UNKNOWN_SHELF` |
| `Daisy_Identity_DecodeNodeRole` | 無獨立設定列出 | `DAISY_NODE_FIRST`、`DAISY_NODE_NON_FIRST_CANDIDATE` |
| `Daisy_Identity_Evaluate` | `identity`、`status`、`DAISY_STATUS_OK` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
