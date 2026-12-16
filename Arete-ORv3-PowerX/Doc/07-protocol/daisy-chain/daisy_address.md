# daisy_address — 設計與實作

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
| Daisy_Address_Init | Daisy_Status_t | Daisy_AddressContext_t *context | 初始化 context 並檢查前置條件 |
| Daisy_Address_SetCandidate | Daisy_Status_t | Daisy_AddressContext_t *context, const Daisy_AddressCandidate_t *candidate | 設定資料或狀態 |
| Daisy_Address_GetCandidate | Daisy_Status_t | const Daisy_AddressContext_t *context, Daisy_AddressCandidate_t *candidate | 取得狀態或資料 |
| Daisy_Address_Invalidate | Daisy_Status_t | Daisy_AddressContext_t *context | 使目前操作失效 |
| Daisy_Address_IsValid | bool | const Daisy_AddressContext_t *context | 判斷條件 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Daisy_AddressCandidate_t | struct | Daisy_ShelfType_t shelf_type |
| Daisy_AddressCandidate_t | struct | uint8_t modbus_address |
| Daisy_AddressCandidate_t | struct | uint8_t bbu_address |
| Daisy_AddressCandidate_t | struct | bool has_bbu_address |
| Daisy_AddressContext_t | struct | Daisy_AddressCandidate_t candidate |
| Daisy_AddressContext_t | struct | bool initialized |
| Daisy_AddressContext_t | struct | bool candidate_available |

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| DAISY_ADDRESS_MODBUS_MIN | (1U) |
| DAISY_ADDRESS_MODBUS_MAX | (247U) |
| DAISY_ADDRESS_BBU_MAX | (15U) |
| DAISY_ADDRESS_PRODUCTION_ENABLED | (0U) |

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `clear_candidate` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `clear_context_candidate` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `candidate_in_range` | `modbus_address`、`DAISY_ADDRESS_MODBUS_MIN`、`DAISY_ADDRESS_MODBUS_MAX` | `false`、`0U`、`DAISY_ADDRESS_BBU_MAX` |
| `Daisy_Address_Init` | `context` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK` |
| `Daisy_Address_SetCandidate` | `context`、`initialized`、`candidate` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_Address_GetCandidate` | `candidate`、`context`、`initialized`、`candidate_available` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_Address_Invalidate` | `context`、`initialized` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_Address_IsValid` | 無獨立設定列出 | `false` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
