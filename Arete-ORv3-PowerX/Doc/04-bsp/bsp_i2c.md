# bsp_i2c — 設計與實作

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
| BSP_I2C_Init | bool | void | 初始化 context 並檢查前置條件 |
| BSP_I2C_IsAvailable | bool | BSP_I2C_Bus_t bus | 判斷條件 |
| BSP_I2C_IsDeviceReady | HAL_StatusTypeDef | BSP_I2C_Bus_t bus, uint8_t address, uint32_t trials, uint32_t timeout_ms | 判斷條件 |
| BSP_I2C_Read | HAL_StatusTypeDef | BSP_I2C_Bus_t bus, uint8_t address, uint8_t *data, uint16_t size, uint32_t timeout_ms | 讀取資料 |
| BSP_I2C_Write | HAL_StatusTypeDef | BSP_I2C_Bus_t bus, uint8_t address, const uint8_t *data, uint16_t size, uint32_t timeout_ms | 寫入資料 |
| BSP_I2C_MemRead | HAL_StatusTypeDef | BSP_I2C_Bus_t bus, uint8_t address, uint16_t mem_address, uint16_t mem_address_size, uint8_t *data, uint16_t size, uint32_t timeout_ms | 執行 MemRead 對應操作；依下列條件與回傳判定結果 |
| BSP_I2C_MemWrite | HAL_StatusTypeDef | BSP_I2C_Bus_t bus, uint8_t address, uint16_t mem_address, uint16_t mem_address_size, const uint8_t *data, uint16_t size, uint32_t timeout_ms | 執行 MemWrite 對應操作；依下列條件與回傳判定結果 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| BSP_I2C_Bus_t | enum | BSP_I2C_SHELF = 0 |
| BSP_I2C_Bus_t | enum | BSP_I2C_BOARD |
| BSP_I2C_Bus_t | enum | BSP_I2C_BUS_COUNT |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `BSP_I2C_IsValidAddress` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `BSP_I2C_IsValidTimeout` | 無獨立設定列出 | `0U`、`HAL_MAX_DELAY` |
| `BSP_I2C_IsValidMemAddress` | `mem_address_size`、`I2C_MEMADD_SIZE_8BIT` | `I2C_MEMADD_SIZE_16BIT` |
| `BSP_I2C_ToHALAddress` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `BSP_I2C_IsAvailable` | `handle`、`Instance`、`Init`、`AddressingMode`、`I2C_ADDRESSINGMODE_7BIT`、`Timing` | `false`、`HAL_I2C_STATE_RESET` |
| `BSP_I2C_Init` | `BSP_I2C_SHELF`、`BSP_I2C_BOARD`、`shelf`、`Instance`、`HAL_I2C_STATE_READY` | `false`、`true` |
| `BSP_I2C_IsDeviceReady` | `trials` | `HAL_ERROR` |
| `BSP_I2C_Read` | `data`、`size` | `HAL_ERROR` |
| `BSP_I2C_Write` | `data`、`size` | `HAL_ERROR` |
| `BSP_I2C_MemRead` | `data`、`size` | `HAL_ERROR` |
| `BSP_I2C_MemWrite` | `data`、`size` | `HAL_ERROR` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
