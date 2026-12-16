# device_manager — 設計與實作

## 模組責任與設計原理

以固定 slot 與 function pointer 分離裝置生命週期及具體 driver。

靜態裝置管理與 callback 生命週期；context 必須由呼叫者維持有效，不應把暫時 stack 物件註冊為長期裝置。

## 執行流程

```mermaid
flowchart TD
 N0["初始化 manager"]
 N1["註冊 descriptor"]
 N2["初始化裝置"]
 N3["process/recover"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| Device_Manager_Init | void | void | 初始化 context 並檢查前置條件 |
| Device_Manager_IsInitialized | bool | void | 判斷條件 |
| Device_Manager_Register | Device_Status_t | const Device_Descriptor_t *descriptor | 執行 Register 對應操作；依下列條件與回傳判定結果 |
| Device_Manager_InitDevice | Device_Status_t | Device_Id_t id | 初始化 context 並檢查前置條件 |
| Device_Manager_InitAll | Device_Status_t | void | 初始化 context 並檢查前置條件 |
| Device_Manager_Process | void | uint32_t now_ms | 推進非同步處理與狀態 |
| Device_Manager_Recover | Device_Status_t | Device_Id_t id | 嘗試復原 |
| Device_Manager_GetInfo | Device_Status_t | Device_Id_t id, Device_Info_t *info | 取得狀態或資料 |
| Device_Manager_IsRegistered | bool | Device_Id_t id | 判斷條件 |
| Device_Manager_GetCount | uint32_t | void | 取得狀態或資料 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `UpdateState` | `status`、`DEVICE_STATUS_OK` | 依 API 契約／下層結果 |
| `Device_Manager_Init` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `Device_Manager_IsInitialized` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `Device_Manager_Register` | `descriptor`、`name`、`ops`、`init`、`id`、`device_count`、`DEVICE_MANAGER_MAX_DEVICES` | `DEVICE_STATUS_NOT_INITIALIZED`、`DEVICE_STATUS_INVALID_ARGUMENT`、`DEVICE_STATUS_ALREADY_REGISTERED`、`DEVICE_STATUS_NO_RESOURCE`、`DEVICE_STATUS_OK` |
| `Device_Manager_InitDevice` | `slot`、`state`、`DEVICE_STATE_READY`、`DEVICE_STATE_REGISTERED` | `DEVICE_STATUS_NOT_INITIALIZED`、`DEVICE_STATUS_NOT_REGISTERED`、`DEVICE_STATUS_OK`、`DEVICE_STATUS_INVALID_STATE` |
| `Device_Manager_InitAll` | `state`、`DEVICE_STATE_REGISTERED`、`DEVICE_STATE_READY`、`status`、`DEVICE_STATUS_OK`、`result` | `DEVICE_STATUS_NOT_INITIALIZED` |
| `Device_Manager_Process` | `state`、`DEVICE_STATE_READY`、`descriptor`、`process`、`status`、`DEVICE_STATUS_OK`、`DEVICE_STATUS_BUSY` | `void` |
| `Device_Manager_Recover` | `slot`、`state`、`DEVICE_STATE_ERROR`、`descriptor`、`recover` | `DEVICE_STATUS_NOT_INITIALIZED`、`DEVICE_STATUS_NOT_REGISTERED`、`DEVICE_STATUS_INVALID_STATE`、`DEVICE_STATUS_UNSUPPORTED` |
| `Device_Manager_GetInfo` | `info`、`slot` | `DEVICE_STATUS_NOT_INITIALIZED`、`DEVICE_STATUS_INVALID_ARGUMENT`、`DEVICE_STATUS_NOT_REGISTERED`、`DEVICE_STATUS_OK` |
| `Device_Manager_IsRegistered` | 無獨立設定列出 | `false`、`NULL` |
| `Device_Manager_GetCount` | 無獨立設定列出 | 依 API 契約／下層結果 |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

context 由 caller 維持；main context 執行；未註冊 driver 不會自動出現。
