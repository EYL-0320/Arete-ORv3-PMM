# bsp_gpio — 設計與實作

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
| BSP_GPIO_Init | bool | void | 初始化 context 並檢查前置條件 |
| BSP_GPIO_ReadModulePresent | bool | uint8_t slot, bool *present | 讀取資料 |
| BSP_GPIO_ReadModuleAlert | bool | uint8_t slot, bool *alert | 讀取資料 |
| BSP_GPIO_ReadPresentMask | bool | uint8_t *mask | 讀取資料 |
| BSP_GPIO_ReadAlertMask | bool | uint8_t *mask | 讀取資料 |
| BSP_GPIO_ReadAddrId | bool | uint8_t *addr_id | 讀取資料 |
| BSP_GPIO_ReadIshMissing | bool | bool *missing | 讀取資料 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `gpio_pin_is_valid` | `gpio`、`port`、`pin` | `false`、`true` |
| `gpio_pin_is_input` | 無獨立設定列出 | `false`、`MODER`、`0U` |
| `gpio_read_logical` | 無獨立設定列出 | `GPIO_PIN_RESET`、`GPIO_PIN_SET` |
| `gpio_read_mask` | `pins`、`mask`、`count` | `false`、`true` |
| `BSP_GPIO_Init` | `port`、`pin` | `false`、`true` |
| `BSP_GPIO_ReadModulePresent` | `slot`、`BSP_GPIO_MODULE_COUNT`、`present` | `false`、`true` |
| `BSP_GPIO_ReadModuleAlert` | `slot`、`BSP_GPIO_MODULE_COUNT`、`alert` | `false`、`true` |
| `BSP_GPIO_ReadPresentMask` | 無獨立設定列出 | `BSP_GPIO_MODULE_COUNT`、`BSP_GPIO_PRESENT_ACTIVE_LOW`、`0U` |
| `BSP_GPIO_ReadAlertMask` | 無獨立設定列出 | `BSP_GPIO_MODULE_COUNT`、`BSP_GPIO_ALERT_ACTIVE_LOW`、`0U` |
| `BSP_GPIO_ReadAddrId` | 無獨立設定列出 | `BSP_GPIO_ADDR_ID_BITS`、`false` |
| `BSP_GPIO_ReadIshMissing` | `missing` | `false`、`true` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
