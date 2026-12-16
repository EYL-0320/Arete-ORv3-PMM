# Core/Inc/main.h

此頁為目前配置的配置摘要。修改前須確認 CubeMX 生成區、USER CODE 區、linker 與 BSP 的一致性。配置不等於實體量測結果。

## 關鍵配置

| 設定或宣告 |
| --- |
| #define NTC_09_Pin GPIO_PIN_0 |
| #define NTC_09_GPIO_Port GPIOC |
| #define NTC_10_Pin GPIO_PIN_1 |
| #define NTC_10_GPIO_Port GPIOC |
| #define NTC_11_Pin GPIO_PIN_2 |
| #define NTC_11_GPIO_Port GPIOC |
| #define NTC_12_Pin GPIO_PIN_3 |
| #define NTC_12_GPIO_Port GPIOC |
| #define NTC_01_Pin GPIO_PIN_0 |
| #define NTC_01_GPIO_Port GPIOA |
| #define NTC_02_Pin GPIO_PIN_1 |
| #define NTC_02_GPIO_Port GPIOA |
| #define NTC_03_Pin GPIO_PIN_4 |
| #define NTC_03_GPIO_Port GPIOA |
| #define NTC_04_Pin GPIO_PIN_5 |
| #define NTC_04_GPIO_Port GPIOA |
| #define NTC_05_Pin GPIO_PIN_6 |
| #define NTC_05_GPIO_Port GPIOA |
| #define NTC_06_Pin GPIO_PIN_7 |
| #define NTC_06_GPIO_Port GPIOA |
| #define NTC_07_Pin GPIO_PIN_0 |
| #define NTC_07_GPIO_Port GPIOB |
| #define NTC_08_Pin GPIO_PIN_1 |
| #define NTC_08_GPIO_Port GPIOB |
| #define ADDR_ID_0_Pin GPIO_PIN_0 |
| #define ADDR_ID_0_GPIO_Port GPIOG |
| #define ADDR_ID_1_Pin GPIO_PIN_1 |
| #define ADDR_ID_1_GPIO_Port GPIOG |
| #define MODULE_ALERT_3_Pin GPIO_PIN_8 |
| #define MODULE_ALERT_3_GPIO_Port GPIOD |
| #define MODULE_ALERT_4_Pin GPIO_PIN_9 |
| #define MODULE_ALERT_4_GPIO_Port GPIOD |
| #define MODULE_ALERT_5_Pin GPIO_PIN_10 |
| #define MODULE_ALERT_5_GPIO_Port GPIOD |
| #define MODULE_ALERT_6_Pin GPIO_PIN_11 |
| #define MODULE_ALERT_6_GPIO_Port GPIOD |
| #define ADDR_ID_2_Pin GPIO_PIN_2 |
| #define ADDR_ID_2_GPIO_Port GPIOG |
| #define ISH_MISSING_Pin GPIO_PIN_3 |
| #define ISH_MISSING_GPIO_Port GPIOG |
| #define PMM_OK_Pin GPIO_PIN_4 |
| #define PMM_OK_GPIO_Port GPIOG |
| #define PMM_FAULT_Pin GPIO_PIN_5 |
| #define PMM_FAULT_GPIO_Port GPIOG |
| #define EEPROM_WP_Pin GPIO_PIN_6 |
| #define EEPROM_WP_GPIO_Port GPIOG |
| #define MODULE_PRESENT_1_Pin GPIO_PIN_0 |
| #define MODULE_PRESENT_1_GPIO_Port GPIOD |
| #define MODULE_PRESENT_2_Pin GPIO_PIN_1 |
| #define MODULE_PRESENT_2_GPIO_Port GPIOD |
| #define MODULE_PRESENT_3_Pin GPIO_PIN_2 |
| #define MODULE_PRESENT_3_GPIO_Port GPIOD |
| #define MODULE_PRESENT_4_Pin GPIO_PIN_3 |
| #define MODULE_PRESENT_4_GPIO_Port GPIOD |
| #define MODULE_PRESENT_5_Pin GPIO_PIN_4 |
| #define MODULE_PRESENT_5_GPIO_Port GPIOD |
| #define MODULE_PRESENT_6_Pin GPIO_PIN_5 |
| #define MODULE_PRESENT_6_GPIO_Port GPIOD |
| #define MODULE_ALERT_1_Pin GPIO_PIN_6 |
| #define MODULE_ALERT_1_GPIO_Port GPIOD |
| #define MODULE_ALERT_2_Pin GPIO_PIN_7 |
| #define MODULE_ALERT_2_GPIO_Port GPIOD |

## 初始化與依賴索引

依原始配置檔與 CMake target 確認。

限制：靜態配置不代表硬體量測或重新編譯結果。
