# daisy_topology — 設計與實作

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
| Daisy_Topology_Init | Daisy_Status_t | Daisy_Topology_t *topology | 初始化 context 並檢查前置條件 |
| Daisy_Topology_IsConsistent | bool | const Daisy_Topology_t *topology | 判斷條件 |
| Daisy_Topology_Append | Daisy_Status_t | Daisy_Topology_t *topology, Daisy_ShelfType_t shelf_type | 追加資料 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Daisy_Topology_t | struct | uint16_t position |
| Daisy_Topology_t | struct | uint16_t psu_count |
| Daisy_Topology_t | struct | uint16_t bbu_count |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `Daisy_Topology_Init` | `topology` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK` |
| `Daisy_Topology_IsConsistent` | `topology` | `false` |
| `Daisy_Topology_Append` | `topology`、`shelf_type`、`DAISY_SHELF_PSU`、`DAISY_SHELF_BBU`、`position`、`UINT16_MAX` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_UNKNOWN_SHELF`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
