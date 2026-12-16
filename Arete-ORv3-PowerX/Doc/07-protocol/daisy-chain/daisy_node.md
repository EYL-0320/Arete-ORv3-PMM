# daisy_node — 設計與實作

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
| Daisy_Node_Init | Daisy_Status_t | Daisy_NodeContext_t *node | 初始化 context 並檢查前置條件 |
| Daisy_Node_SetIdentity | Daisy_Status_t | Daisy_NodeContext_t *node, uint8_t raw_shelf_id, bool a2_high | 設定資料或狀態 |
| Daisy_Node_Invalidate | Daisy_Status_t | Daisy_NodeContext_t *node | 使目前操作失效 |
| Daisy_Node_Reset | Daisy_Status_t | Daisy_NodeContext_t *node | 重設狀態；不等同硬體復原 |
| Daisy_Node_GetIdentity | Daisy_Status_t | const Daisy_NodeContext_t *node, Daisy_Identity_t *identity | 取得狀態或資料 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Daisy_NodeState_t | enum | DAISY_NODE_STATE_UNINITIALIZED = 0 |
| Daisy_NodeState_t | enum | DAISY_NODE_STATE_WAIT_IDENTITY |
| Daisy_NodeState_t | enum | DAISY_NODE_STATE_IDENTITY_READY |
| Daisy_NodeState_t | enum | DAISY_NODE_STATE_FAULT |
| Daisy_NodeFault_t | enum | DAISY_NODE_FAULT_NONE = 0 |
| Daisy_NodeFault_t | enum | DAISY_NODE_FAULT_INVALID_IDENTITY |
| Daisy_NodeFault_t | enum | DAISY_NODE_FAULT_IDENTITY_CHANGED |
| Daisy_NodeFault_t | enum | DAISY_NODE_FAULT_EXTERNAL |
| Daisy_NodeContext_t | struct | Daisy_NodeState_t state |
| Daisy_NodeContext_t | struct | Daisy_NodeFault_t fault |
| Daisy_NodeContext_t | struct | Daisy_Identity_t identity |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `clear_identity` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `enter_fault` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `Daisy_Node_Init` | `node` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK` |
| `Daisy_Node_SetIdentity` | `node`、`state`、`DAISY_NODE_STATE_WAIT_IDENTITY`、`DAISY_NODE_STATE_IDENTITY_READY`、`status`、`DAISY_STATUS_OK`、`identity`、`shelf_type`、`node_role` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |
| `Daisy_Node_Invalidate` | `node`、`state`、`DAISY_NODE_STATE_FAULT`、`DAISY_NODE_STATE_WAIT_IDENTITY`、`DAISY_NODE_STATE_IDENTITY_READY` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_OK`、`DAISY_STATUS_NOT_AVAILABLE` |
| `Daisy_Node_Reset` | `node`、`state`、`DAISY_NODE_STATE_WAIT_IDENTITY`、`DAISY_NODE_STATE_IDENTITY_READY`、`DAISY_NODE_STATE_FAULT` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE` |
| `Daisy_Node_GetIdentity` | `identity`、`node`、`state`、`DAISY_NODE_STATE_IDENTITY_READY` | `DAISY_STATUS_INVALID_ARGUMENT`、`DAISY_STATUS_NOT_AVAILABLE`、`DAISY_STATUS_OK` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
