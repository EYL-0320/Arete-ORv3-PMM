# bsp_adc — 設計與實作

## 模組責任與設計原理

隔離 HAL 與上層；硬體資源以 CubeMX 和 MSP 為準。非同步事件、abort 與 quiescence 必須分開檢查。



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
| BSP_ADC_Init | bool | void | 初始化 context 並檢查前置條件 |
| BSP_ADC_Start | bool | void | 啟動操作 |
| BSP_ADC_Process | void | void | 推進非同步處理與狀態 |
| BSP_ADC_GetState | BSP_ADC_State_t | void | 取得狀態或資料 |
| BSP_ADC_IsBusy | bool | void | 判斷條件 |
| BSP_ADC_IsDataReady | bool | void | 判斷條件 |
| BSP_ADC_ReadRaw | bool | BSP_ADC_Channel_t channel, uint16_t *value | 讀取資料 |
| BSP_ADC_ReadAllRaw | bool | BSP_ADC_Snapshot_t *snapshot | 讀取資料 |
| BSP_ADC_GetLastError | bool | BSP_ADC_ErrorInfo_t *error | 取得狀態或資料 |
| BSP_ADC_Abort | bool | void | 中止操作 |
| BSP_ADC_Recover | bool | void | 嘗試復原 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_01 = 0 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_02 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_03 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_04 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_05 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_06 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_07 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_08 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_09 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_10 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_11 |
| BSP_ADC_Channel_t | enum | BSP_ADC_NTC_12 |
| BSP_ADC_Channel_t | enum | BSP_ADC_CHANNEL_COUNT |
| BSP_ADC_State_t | enum | BSP_ADC_STATE_UNINITIALIZED = 0 |
| BSP_ADC_State_t | enum | BSP_ADC_STATE_IDLE |
| BSP_ADC_State_t | enum | BSP_ADC_STATE_BUSY |
| BSP_ADC_State_t | enum | BSP_ADC_STATE_COMPLETE |
| BSP_ADC_State_t | enum | BSP_ADC_STATE_ERROR |
| BSP_ADC_Error_t | enum | BSP_ADC_ERROR_NONE = 0U |
| BSP_ADC_Error_t | enum | BSP_ADC_ERROR_CONFIG = (1U << 0) |
| BSP_ADC_Error_t | enum | BSP_ADC_ERROR_CALIBRATION = (1U << 1) |
| BSP_ADC_Error_t | enum | BSP_ADC_ERROR_START = (1U << 2) |
| BSP_ADC_Error_t | enum | BSP_ADC_ERROR_TIMEOUT = (1U << 3) |
| BSP_ADC_Error_t | enum | BSP_ADC_ERROR_HAL = (1U << 4) |
| BSP_ADC_Error_t | enum | BSP_ADC_ERROR_STOP = (1U << 5) |
| BSP_ADC_Error_t | enum | BSP_ADC_ERROR_DATA = (1U << 6) |
| BSP_ADC_ErrorInfo_t | struct | uint32_t bsp_error |
| BSP_ADC_ErrorInfo_t | struct | uint32_t hal_adc_error |
| BSP_ADC_ErrorInfo_t | struct | uint32_t hal_dma_error |
| BSP_ADC_Snapshot_t | struct | uint16_t raw[BSP_ADC_CHANNEL_COUNT] |
| BSP_ADC_Snapshot_t | struct | uint32_t sequence |
| BSP_ADC_Snapshot_t | struct | uint32_t timestamp_us |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `adc_clear_error` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `adc_capture_hal_errors` | `hal_adc_error`、`HAL_ADC_ERROR_NONE`、`hal_dma_error`、`HAL_DMA_ERROR_NONE`、`BSP_ADC_HANDLE`、`ADC_FLAG_OVR`、`RESET` | 依 API 契約／下層結果 |
| `adc_enter_error` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `adc_config_valid` | `Instance`、`BSP_ADC_INSTANCE`、`BSP_ADC_DMA_INSTANCE`、`DMA_Handle`、`Parent`、`Init`、`Resolution`、`ADC_RESOLUTION_12B`、`DataAlign` | `false`、`true` |
| `adc_is_quiescent` | `BSP_ADC_HANDLE`、`CR`、`ADC_CR_ADEN`、`ADC_CR_ADSTART`、`ADC_CR_JADSTART`、`ADC_CR_ADCAL`、`BSP_ADC_DMA_HANDLE`、`CCR`、`DMA_CCR_EN` | `false`、`true` |
| `adc_can_restart` | `HAL_ADC_STATE_ERROR_INTERNAL`、`HAL_ADC_STATE_ERROR_DMA` | `false`、`true` |
| `adc_disable_events` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `adc_prepare_events` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `adc_stop_dma` | `status`、`HAL_OK` | `false`、`true` |
| `BSP_ADC_Init` | `adc_state`、`BSP_ADC_STATE_IDLE`、`BSP_ADC_STATE_UNINITIALIZED`、`BSP_ADC_HANDLE`、`ADC_SINGLE_ENDED`、`HAL_OK` | `true`、`false` |
| `BSP_ADC_Start` | `adc_state`、`BSP_ADC_STATE_IDLE`、`BSP_ADC_HANDLE`、`BSP_ADC_SAMPLE_COUNT`、`HAL_OK` | `false`、`true` |
| `BSP_ADC_Process` | `adc_state`、`BSP_ADC_STATE_BUSY`、`bsp_error`、`BSP_ADC_ERROR_NONE`、`BSP_ADC_RAW_MAX` | `void` |
| `BSP_ADC_GetState` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `BSP_ADC_IsBusy` | 無獨立設定列出 | `BSP_ADC_STATE_BUSY` |
| `BSP_ADC_IsDataReady` | 無獨立設定列出 | `BSP_ADC_STATE_COMPLETE` |
| `BSP_ADC_ReadRaw` | `value`、`channel`、`BSP_ADC_CHANNEL_COUNT` | `false`、`true` |
| `BSP_ADC_ReadAllRaw` | `snapshot` | `false`、`true` |
| `BSP_ADC_GetLastError` | `error` | `false`、`true` |
| `BSP_ADC_Abort` | `adc_state`、`BSP_ADC_STATE_ERROR`、`BSP_ADC_STATE_BUSY`、`bsp_error`、`BSP_ADC_ERROR_NONE` | `false`、`true` |
| `BSP_ADC_Recover` | `adc_state`、`BSP_ADC_STATE_ERROR` | `false`、`true` |
| `HAL_ADC_ConvCpltCallback` | `hadc`、`BSP_ADC_HANDLE` | `void` |
| `HAL_ADC_ErrorCallback` | `hadc`、`BSP_ADC_HANDLE` | `void` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
