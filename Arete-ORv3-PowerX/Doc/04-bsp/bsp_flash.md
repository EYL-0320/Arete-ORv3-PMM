# bsp_flash — 設計與實作

## 模組責任與設計原理

區隔 application 與 A/B storage，透過 BSP 集中管理 flash 操作。

隔離 HAL 與上層；硬體資源以 CubeMX 和 MSP 為準。非同步事件、abort 與 quiescence 必須分開檢查。

## 執行流程

```mermaid
flowchart TD
 N0["驗證範圍與對齊"]
 N1["檢查 access gate"]
 N2["回傳結果"]
 N0 --> N1
 N1 --> N2
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| BSP_Flash_Init | bool | void | 初始化 context 並檢查前置條件 |
| BSP_Flash_IsAvailable | bool | void | 判斷條件 |
| BSP_Flash_GetRegionInfo | BSP_Flash_Status_t | BSP_Flash_Region_t region, BSP_Flash_RegionInfo_t *info | 取得狀態或資料 |
| BSP_Flash_IsRangeValid | bool | BSP_Flash_Region_t region, uint32_t address, size_t length | 判斷條件 |
| BSP_Flash_Read | BSP_Flash_Status_t | BSP_Flash_Region_t region, uint32_t offset, void *buffer, size_t length | 讀取資料 |
| BSP_Flash_Erase | BSP_Flash_Status_t | BSP_Flash_Region_t region | 執行 Erase 對應操作；依下列條件與回傳判定結果 |
| BSP_Flash_Program | BSP_Flash_Status_t | BSP_Flash_Region_t region, uint32_t offset, const void *buffer, size_t length | 執行 Program 對應操作；依下列條件與回傳判定結果 |
| BSP_Flash_Verify | BSP_Flash_Status_t | BSP_Flash_Region_t region, uint32_t offset, const void *buffer, size_t length | 執行 Verify 對應操作；依下列條件與回傳判定結果 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| BSP_Flash_Region_t | enum | BSP_FLASH_REGION_A = 0 |
| BSP_Flash_Region_t | enum | BSP_FLASH_REGION_B |
| BSP_Flash_Region_t | enum | BSP_FLASH_REGION_COUNT |
| BSP_Flash_Status_t | enum | BSP_FLASH_OK = 0 |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_INVALID_ARGUMENT |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_INVALID_REGION |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_OUT_OF_RANGE |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_ALIGNMENT |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_NOT_INITIALIZED |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_HW_DISABLED |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_BUSY |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_UNLOCK |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_LOCK |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_ERASE |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_PROGRAM |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_VERIFY |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_PROTECTION |
| BSP_Flash_Status_t | enum | BSP_FLASH_ERROR_GEOMETRY |
| BSP_Flash_RegionInfo_t | struct | uint32_t start_address |
| BSP_Flash_RegionInfo_t | struct | uint32_t end_address |
| BSP_Flash_RegionInfo_t | struct | uint32_t size |
| BSP_Flash_RegionInfo_t | struct | uint32_t bank |
| BSP_Flash_RegionInfo_t | struct | uint32_t sector |
| BSP_Flash_RegionInfo_t | struct | uint32_t program_unit |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `Flash_IsRegionValid` | 無獨立設定列出 | `BSP_FLASH_REGION_COUNT` |
| `Flash_IsLayoutValid` | 無獨立設定列出 | `BSP_FLASH_APP_START`、`BSP_FLASH_APP_END`、`BSP_FLASH_STORAGE_A_START`、`BSP_FLASH_STORAGE_A_END`、`BSP_FLASH_STORAGE_B_START`、`BSP_FLASH_STORAGE_B_END`、`BSP_FLASH_STORAGE_START`、`BSP_FLASH_STORAGE_END` |
| `Flash_CheckOffsetRange` | `length`、`offset`、`size` | `BSP_FLASH_ERROR_INVALID_REGION`、`BSP_FLASH_ERROR_INVALID_ARGUMENT`、`BSP_FLASH_ERROR_OUT_OF_RANGE`、`BSP_FLASH_OK` |
| `BSP_Flash_Init` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `BSP_Flash_IsAvailable` | 無獨立設定列出 | `false` |
| `BSP_Flash_GetRegionInfo` | `info` | `BSP_FLASH_ERROR_INVALID_REGION`、`BSP_FLASH_ERROR_INVALID_ARGUMENT`、`BSP_FLASH_OK` |
| `BSP_Flash_IsRangeValid` | `length`、`address`、`start_address`、`end_address` | `false` |
| `BSP_Flash_Read` | `buffer`、`status`、`BSP_FLASH_OK` | `BSP_FLASH_ERROR_INVALID_ARGUMENT`、`BSP_FLASH_ERROR_NOT_INITIALIZED`、`BSP_FLASH_ERROR_HW_DISABLED` |
| `BSP_Flash_Erase` | 無獨立設定列出 | `BSP_FLASH_ERROR_INVALID_REGION`、`BSP_FLASH_ERROR_NOT_INITIALIZED`、`BSP_FLASH_ERROR_HW_DISABLED` |
| `BSP_Flash_Program` | `buffer`、`status`、`BSP_FLASH_OK`、`BSP_FLASH_PROGRAM_UNIT` | `BSP_FLASH_ERROR_INVALID_ARGUMENT`、`BSP_FLASH_ERROR_ALIGNMENT`、`BSP_FLASH_ERROR_NOT_INITIALIZED`、`BSP_FLASH_ERROR_HW_DISABLED` |
| `BSP_Flash_Verify` | `buffer`、`status`、`BSP_FLASH_OK` | `BSP_FLASH_ERROR_INVALID_ARGUMENT`、`BSP_FLASH_ERROR_NOT_INITIALIZED`、`BSP_FLASH_ERROR_HW_DISABLED` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

硬體 access gate 關閉；不代表已完成 A/B 原子更新或實體驗證。
