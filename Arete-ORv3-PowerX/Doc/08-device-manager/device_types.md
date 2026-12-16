# device_types — 設計與實作

## 模組責任與設計原理

靜態裝置管理與 callback 生命週期；context 必須由呼叫者維持有效，不應把暫時 stack 物件註冊為長期裝置。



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
| Device_Status_t | enum | DEVICE_STATUS_OK = 0 |
| Device_Status_t | enum | DEVICE_STATUS_INVALID_ARGUMENT |
| Device_Status_t | enum | DEVICE_STATUS_NOT_INITIALIZED |
| Device_Status_t | enum | DEVICE_STATUS_NOT_REGISTERED |
| Device_Status_t | enum | DEVICE_STATUS_ALREADY_REGISTERED |
| Device_Status_t | enum | DEVICE_STATUS_NO_RESOURCE |
| Device_Status_t | enum | DEVICE_STATUS_INVALID_STATE |
| Device_Status_t | enum | DEVICE_STATUS_BUSY |
| Device_Status_t | enum | DEVICE_STATUS_TIMEOUT |
| Device_Status_t | enum | DEVICE_STATUS_UNSUPPORTED |
| Device_Status_t | enum | DEVICE_STATUS_ERROR |
| Device_State_t | enum | DEVICE_STATE_UNREGISTERED = 0 |
| Device_State_t | enum | DEVICE_STATE_REGISTERED |
| Device_State_t | enum | DEVICE_STATE_READY |
| Device_State_t | enum | DEVICE_STATE_ERROR |
| Device_Ops_t | struct | Device_InitFn_t init |
| Device_Ops_t | struct | Device_ProcessFn_t process |
| Device_Ops_t | struct | Device_RecoverFn_t recover |
| Device_Descriptor_t | struct | Device_Id_t id |
| Device_Descriptor_t | struct | const char *name |
| Device_Descriptor_t | struct | void *context |
| Device_Descriptor_t | struct | Device_Ops_t ops |
| Device_Info_t | struct | Device_Id_t id |
| Device_Info_t | struct | Device_State_t state |
| Device_Info_t | struct | Device_Status_t last_status |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
