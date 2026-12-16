# STM32H563xx_PMM_FLASH.ld

此頁為目前配置的配置摘要。修改前須確認 CubeMX 生成區、USER CODE 區、linker 與 BSP 的一致性。配置不等於實體量測結果。

## 關鍵配置

| 設定或宣告 |
| --- |
| RAM       (xrw) : ORIGIN = 0x20000000, LENGTH = 640K |
| FLASH     (rx)  : ORIGIN = 0x08000000, LENGTH = 2032K |

## 初始化與依賴索引

依原始配置檔與 CMake target 確認。

限制：靜態配置不代表硬體量測或重新編譯結果。
