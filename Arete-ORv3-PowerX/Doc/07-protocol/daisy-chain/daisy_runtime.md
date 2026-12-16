# daisy_runtime — 設計與實作

## 模組責任與設計原理

以 sequence 與微秒時間檢查樣本連續性，交由 monitor 資格化 identity。

A track identity qualification 與 B track candidate allocation 分離；只做協定獨立模型，禁止自動 TX，候選位址不是正式有效位址。

## 執行流程

```mermaid
flowchart TD
 N0["等待樣本"]
 N1["檢查時間與 sequence"]
 N2["monitor qualification"]
 N3["ready 或 fault"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| Daisy_Runtime_Init | Daisy_Status_t | Daisy_RuntimeContext_t *runtime, uint16_t required_samples, uint32_t timeout_us, uint32_t first_sequence, uint32_t now_us | 初始化 context 並檢查前置條件 |
| Daisy_Runtime_AcceptSample | Daisy_Status_t | Daisy_RuntimeContext_t *runtime, const Daisy_IdentitySample_t *sample, uint32_t sequence, uint32_t now_us | 執行 AcceptSample 對應操作；依下列條件與回傳判定結果 |
| Daisy_Runtime_Process | Daisy_Status_t | Daisy_RuntimeContext_t *runtime, uint32_t now_us | 推進非同步處理與狀態 |
| Daisy_Runtime_GetIdentity | Daisy_Status_t | Daisy_RuntimeContext_t *runtime, uint32_t now_us, Daisy_Identity_t *identity | 取得狀態或資料 |
| Daisy_Runtime_Reset | Daisy_Status_t | Daisy_RuntimeContext_t *runtime, uint32_t first_sequence, uint32_t now_us | 重設狀態；不等同硬體復原 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Daisy_RuntimeState_t | enum | DAISY_RUNTIME_UNINITIALIZED = 0 |
| Daisy_RuntimeState_t | enum | DAISY_RUNTIME_WAIT_SAMPLE |
| Daisy_RuntimeState_t | enum | DAISY_RUNTIME_QUALIFYING |
| Daisy_RuntimeState_t | enum | DAISY_RUNTIME_READY |
| Daisy_RuntimeState_t | enum | DAISY_RUNTIME_FAULT |
| Daisy_RuntimeFault_t | enum | DAISY_RUNTIME_FAULT_NONE = 0 |
| Daisy_RuntimeFault_t | enum | DAISY_RUNTIME_FAULT_SEQUENCE |
| Daisy_RuntimeFault_t | enum | DAISY_RUNTIME_FAULT_TIMEOUT |
| Daisy_RuntimeFault_t | enum | DAISY_RUNTIME_FAULT_CLOCK |
| Daisy_RuntimeFault_t | enum | DAISY_RUNTIME_FAULT_MONITOR |
| Daisy_RuntimeContext_t | struct | Daisy_MonitorContext_t monitor |
| Daisy_RuntimeContext_t | struct | Daisy_RuntimeState_t state |
| Daisy_RuntimeContext_t | struct | Daisy_RuntimeFault_t fault |
| Daisy_RuntimeContext_t | struct | uint32_t expected_sequence |
| Daisy_RuntimeContext_t | struct | uint32_t timeout_us |
| Daisy_RuntimeContext_t | struct | uint32_t last_sample_us |
| Daisy_RuntimeContext_t | struct | uint32_t last_observed_us |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `active_state` | 無獨立設定列出 | `DAISY_RUNTIME_WAIT_SAMPLE`、`DAISY_RUNTIME_QUALIFYING`、`DAISY_RUNTIME_READY` |
| `clear_identity` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `enter_fault` | `state`、`DAISY_RUNTIME_FAULT` | `void` |
| `check_time` | `elapsed`、`INT32_MAX`、`timeout_us` | `DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_Runtime_Init` | `runtime`、`required_samples`、`timeout_us`、`INT32_MAX`、`status`、`DAISY_STATUS_OK` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK` |
| `Daisy_Runtime_AcceptSample` | `runtime`、`sample`、`status`、`DAISY_STATUS_OK`、`sequence`、`expected_sequence`、`monitor`、`state`、`DAISY_MONITOR_FAULT` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_Runtime_Process` | `runtime`、`status`、`DAISY_STATUS_OK` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_RUNTIME_READY`、`DAISY_STATUS_OK`、`DAISY_STATUS_NOT_AVAILABLE` |
| `Daisy_Runtime_GetIdentity` | `identity`、`runtime`、`monitor`、`status`、`DAISY_STATUS_OK` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK` |
| `Daisy_Runtime_Reset` | `runtime`、`state`、`DAISY_RUNTIME_FAULT`、`timeout_us`、`INT32_MAX`、`status`、`DAISY_STATUS_OK` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

caller 提供一致樣本與時間；沒有實體 GPIO 取樣或 wire protocol。
