# daisy_address_runtime — 設計與實作

## 模組責任與設計原理

先綁定已確認 identity，再以 topology 與 allocation table 產生候選位址；不直接啟用實際位址。

A track identity qualification 與 B track candidate allocation 分離；只做協定獨立模型，禁止自動 TX，候選位址不是正式有效位址。

## 執行流程

```mermaid
flowchart TD
 N0["等待 identity"]
 N1["等待 allocation"]
 N2["驗證 topology/table"]
 N3["候選 ready 或 fault"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| Daisy_AddressRuntime_Init | Daisy_Status_t | Daisy_AddressRuntime_t *runtime | 初始化 context 並檢查前置條件 |
| Daisy_AddressRuntime_BindIdentity | Daisy_Status_t | Daisy_AddressRuntime_t *runtime, const Daisy_Identity_t *identity | 執行 BindIdentity 對應操作；依下列條件與回傳判定結果 |
| Daisy_AddressRuntime_Allocate | Daisy_Status_t | Daisy_AddressRuntime_t *runtime, const Daisy_Topology_t *topology, const Daisy_AllocationEntry_t *entries, size_t count | 執行 Allocate 對應操作；依下列條件與回傳判定結果 |
| Daisy_AddressRuntime_GetCandidate | Daisy_Status_t | const Daisy_AddressRuntime_t *runtime, Daisy_AddressCandidate_t *candidate | 取得狀態或資料 |
| Daisy_AddressRuntime_Invalidate | Daisy_Status_t | Daisy_AddressRuntime_t *runtime | 使目前操作失效 |
| Daisy_AddressRuntime_Reset | Daisy_Status_t | Daisy_AddressRuntime_t *runtime | 重設狀態；不等同硬體復原 |
| Daisy_AddressRuntime_IsProductionValid | bool | const Daisy_AddressRuntime_t *runtime | 判斷條件 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Daisy_AddressRuntimeState_t | enum | DAISY_AR_UNINITIALIZED = 0 |
| Daisy_AddressRuntimeState_t | enum | DAISY_AR_WAIT_IDENTITY |
| Daisy_AddressRuntimeState_t | enum | DAISY_AR_WAIT_ALLOCATION |
| Daisy_AddressRuntimeState_t | enum | DAISY_AR_CANDIDATE_READY |
| Daisy_AddressRuntimeState_t | enum | DAISY_AR_FAULT |
| Daisy_AddressRuntimeFault_t | enum | DAISY_AR_FAULT_NONE = 0 |
| Daisy_AddressRuntimeFault_t | enum | DAISY_AR_FAULT_IDENTITY |
| Daisy_AddressRuntimeFault_t | enum | DAISY_AR_FAULT_TOPOLOGY |
| Daisy_AddressRuntimeFault_t | enum | DAISY_AR_FAULT_ALLOCATION |
| Daisy_AddressRuntimeFault_t | enum | DAISY_AR_FAULT_EXTERNAL |
| Daisy_AddressRuntime_t | struct | Daisy_AddressRuntimeState_t state |
| Daisy_AddressRuntime_t | struct | Daisy_AddressRuntimeFault_t fault |
| Daisy_AddressRuntime_t | struct | Daisy_Identity_t identity |
| Daisy_AddressRuntime_t | struct | Daisy_Topology_t topology |
| Daisy_AddressRuntime_t | struct | Daisy_AddressCandidate_t candidate |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `active_state` | 無獨立設定列出 | `DAISY_AR_WAIT_IDENTITY`、`DAISY_AR_WAIT_ALLOCATION`、`DAISY_AR_CANDIDATE_READY` |
| `clear_candidate` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `enter_fault` | `state`、`DAISY_AR_FAULT` | 依 API 契約／下層結果 |
| `identity_supported` | 無獨立設定列出 | `DAISY_ADDRESS_INVALID` |
| `Daisy_AddressRuntime_Init` | `runtime` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK` |
| `Daisy_AddressRuntime_BindIdentity` | `runtime`、`identity`、`state`、`DAISY_AR_WAIT_IDENTITY`、`shelf_type`、`node_role` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_AddressRuntime_Allocate` | `runtime`、`topology`、`entries`、`state`、`DAISY_AR_WAIT_ALLOCATION`、`position`、`identity`、`node_role`、`DAISY_NODE_FIRST` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_AddressRuntime_GetCandidate` | `candidate`、`runtime`、`state`、`DAISY_AR_CANDIDATE_READY` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_AddressRuntime_Invalidate` | `runtime`、`state`、`DAISY_AR_FAULT` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK`、`DAISY_STATUS_NOT_AVAILABLE` |
| `Daisy_AddressRuntime_Reset` | `runtime`、`state`、`DAISY_AR_FAULT` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE` |
| `Daisy_AddressRuntime_IsProductionValid` | 無獨立設定列出 | `false` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

候選不代表正式分配；production gate 關閉；caller 保證資料新鮮及故障傳遞。
