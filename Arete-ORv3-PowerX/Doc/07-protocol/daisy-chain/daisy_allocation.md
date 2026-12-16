# daisy_allocation — 設計與實作

## 模組責任與設計原理

以完整表格驗證 position、Modbus 與 BBU 位址唯一性，再依 position/shelf 查找。

A track identity qualification 與 B track candidate allocation 分離；只做協定獨立模型，禁止自動 TX，候選位址不是正式有效位址。

## 執行流程

```mermaid
flowchart TD
 N0["驗證表格"]
 N1["檢查重複"]
 N2["查找"]
 N3["輸出候選"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| Daisy_Allocation_Validate | Daisy_Status_t | const Daisy_AllocationEntry_t *entries, size_t count | 驗證輸入 |
| Daisy_Allocation_Lookup | Daisy_Status_t | const Daisy_AllocationEntry_t *entries, size_t count, uint16_t position, Daisy_ShelfType_t shelf_type, Daisy_AddressCandidate_t *candidate | 查找對應項目 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Daisy_AllocationEntry_t | struct | uint16_t position |
| Daisy_AllocationEntry_t | struct | Daisy_AddressCandidate_t candidate |

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| DAISY_ALLOCATION_MAX_ENTRIES | (247U) |

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `shelf_supported` | 無獨立設定列出 | `DAISY_SHELF_PSU`、`DAISY_SHELF_BBU` |
| `Daisy_Allocation_Validate` | `entries`、`count`、`DAISY_ALLOCATION_MAX_ENTRIES`、`DAISY_STATUS_OK`、`position`、`candidate`、`modbus_address`、`bbu_address` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_Allocation_Lookup` | `candidate`、`entries`、`count`、`DAISY_ALLOCATION_MAX_ENTRIES`、`position`、`status`、`DAISY_STATUS_OK`、`shelf_type` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

合成表格不是正式 allocation 規格；不保證整條鏈的真實拓樸。
