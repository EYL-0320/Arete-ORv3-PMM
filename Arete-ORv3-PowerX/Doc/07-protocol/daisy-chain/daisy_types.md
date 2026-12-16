# daisy_types — 設計與實作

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

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Daisy_Status_t | enum | DAISY_STATUS_OK = 0 |
| Daisy_Status_t | enum | DAISY_STATUS_INVALID_ARGUMENT |
| Daisy_Status_t | enum | DAISY_STATUS_UNKNOWN_SHELF |
| Daisy_Status_t | enum | DAISY_STATUS_NOT_AVAILABLE |
| Daisy_ShelfType_t | enum | DAISY_SHELF_UNKNOWN = 0 |
| Daisy_ShelfType_t | enum | DAISY_SHELF_PSU |
| Daisy_ShelfType_t | enum | DAISY_SHELF_BBU |
| Daisy_NodeRole_t | enum | DAISY_NODE_UNKNOWN = 0 |
| Daisy_NodeRole_t | enum | DAISY_NODE_FIRST |
| Daisy_NodeRole_t | enum | DAISY_NODE_NON_FIRST_CANDIDATE |
| Daisy_AddressValidity_t | enum | DAISY_ADDRESS_INVALID = 0 |
| Daisy_AddressValidity_t | enum | DAISY_ADDRESS_VALID |
| Daisy_Identity_t | struct | Daisy_ShelfType_t shelf_type |
| Daisy_Identity_t | struct | Daisy_NodeRole_t node_role |
| Daisy_Identity_t | struct | Daisy_AddressValidity_t address_validity |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
