# CMakeLists.txt

此頁為目前配置的配置摘要。修改前須確認 CubeMX 生成區、USER CODE 區、linker 與 BSP 的一致性。配置不等於實體量測結果。

## 關鍵配置

| 設定或宣告 |
| --- |
| set(CMAKE_C_STANDARD 11) |
| set(CMAKE_C_STANDARD_REQUIRED ON) |
| set(CMAKE_C_EXTENSIONS ON) |
| set(CMAKE_BUILD_TYPE "Debug") |
| set(CMAKE_PROJECT_NAME Arete-ORv3-PowerX) |
| set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE) |
| add_executable(${CMAKE_PROJECT_NAME}) |
| target_sources(${CMAKE_PROJECT_NAME} PRIVATE |
| target_link_libraries(${CMAKE_PROJECT_NAME} |
| target_sources(${CMAKE_PROJECT_NAME} PRIVATE |
| target_sources(${CMAKE_PROJECT_NAME} PRIVATE |
| target_sources(${CMAKE_PROJECT_NAME} PRIVATE |

## 初始化與依賴索引

依原始配置檔與 CMake target 確認。

限制：靜態配置不代表硬體量測或重新編譯結果。
