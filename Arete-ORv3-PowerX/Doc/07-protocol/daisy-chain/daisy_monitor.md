# daisy_monitor — 設計與實作

## 模組責任與設計原理

連續相同樣本達門檻才接受 identity；資格化中變動重新計數，ready 後變動視為 fault。

A track identity qualification 與 B track candidate allocation 分離；只做協定獨立模型，禁止自動 TX，候選位址不是正式有效位址。

## 執行流程

```mermaid
flowchart TD
 N0["接收樣本"]
 N1["驗證"]
 N2["累計穩定次數"]
 N3["ready 或 fault"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| Daisy_Monitor_Init | Daisy_Status_t | Daisy_MonitorContext_t *monitor, uint16_t required_samples | 初始化 context 並檢查前置條件 |
| Daisy_Monitor_PushSample | Daisy_Status_t | Daisy_MonitorContext_t *monitor, const Daisy_IdentitySample_t *sample | 加入資料 |
| Daisy_Monitor_GetIdentity | Daisy_Status_t | const Daisy_MonitorContext_t *monitor, Daisy_Identity_t *identity | 取得狀態或資料 |
| Daisy_Monitor_Reset | Daisy_Status_t | Daisy_MonitorContext_t *monitor | 重設狀態；不等同硬體復原 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Daisy_MonitorState_t | enum | DAISY_MONITOR_UNINITIALIZED = 0 |
| Daisy_MonitorState_t | enum | DAISY_MONITOR_QUALIFYING |
| Daisy_MonitorState_t | enum | DAISY_MONITOR_READY |
| Daisy_MonitorState_t | enum | DAISY_MONITOR_FAULT |
| Daisy_MonitorFault_t | enum | DAISY_MONITOR_FAULT_NONE = 0 |
| Daisy_MonitorFault_t | enum | DAISY_MONITOR_FAULT_SAMPLE_INVALID |
| Daisy_MonitorFault_t | enum | DAISY_MONITOR_FAULT_NODE_REJECTED |
| Daisy_IdentitySample_t | struct | uint8_t raw_shelf_id |
| Daisy_IdentitySample_t | struct | bool a2_high |
| Daisy_IdentitySample_t | struct | bool valid |
| Daisy_MonitorContext_t | struct | Daisy_NodeContext_t node |
| Daisy_MonitorContext_t | struct | Daisy_MonitorState_t state |
| Daisy_MonitorContext_t | struct | Daisy_MonitorFault_t fault |
| Daisy_MonitorContext_t | struct | uint16_t required_samples |
| Daisy_MonitorContext_t | struct | uint16_t stable_samples |
| Daisy_MonitorContext_t | struct | uint8_t candidate_shelf_id |
| Daisy_MonitorContext_t | struct | bool candidate_a2_high |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `clear_candidate` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `enter_fault` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `valid_shelf_id` | 無獨立設定列出 | `DAISY_SHELF_ID_PSU`、`DAISY_SHELF_ID_BBU` |
| `Daisy_Monitor_Init` | `monitor`、`required_samples`、`status`、`DAISY_STATUS_OK` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK` |
| `Daisy_Monitor_PushSample` | `monitor`、`sample`、`state`、`DAISY_MONITOR_QUALIFYING`、`DAISY_MONITOR_READY`、`valid`、`raw_shelf_id`、`status`、`DAISY_STATUS_OK` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_Monitor_GetIdentity` | `identity`、`monitor`、`node`、`state`、`DAISY_MONITOR_READY` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE` |
| `Daisy_Monitor_Reset` | `monitor`、`state`、`DAISY_MONITOR_QUALIFYING`、`DAISY_MONITOR_READY`、`DAISY_MONITOR_FAULT`、`required_samples`、`status`、`DAISY_STATUS_OK` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

沒有時間或 sequence 保證，由 runtime/caller 提供。
