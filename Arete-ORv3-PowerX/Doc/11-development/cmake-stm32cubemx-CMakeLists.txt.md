# cmake/stm32cubemx/CMakeLists.txt

此頁為目前配置的配置摘要。修改前須確認 CubeMX 生成區、USER CODE 區、linker 與 BSP 的一致性。配置不等於實體量測結果。

## 關鍵配置

| 設定或宣告 |
| --- |
| target_sources(STM32_Drivers PRIVATE ${STM32_Drivers_Src}) |
| target_link_libraries(STM32_Drivers PUBLIC stm32cubemx) |
| target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${MX_Application_Src}) |
| target_link_libraries(${CMAKE_PROJECT_NAME} ${MX_LINK_LIBS}) |

## 初始化與依賴索引

依原始配置檔與 CMake target 確認。

限制：靜態配置不代表硬體量測或重新編譯結果。
