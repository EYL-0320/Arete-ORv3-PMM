# 除錯與定位

| 現象 | 首要檢查 | 判定限制 |
|---|---|---|
| RX 無資料 | port 是否明確啟用、HAL callback、BSP event、ring used | 不以 IDLE 推定 RTU frame 完成 |
| TX busy | staging ownership、token、abort/quiescence | 不強制釋放仍由 DMA 使用的記憶體 |
| Modbus timeout | provider 時間基準、frame gap、response matching | 不自動重送 |
| Daisy 無有效地址 | identity qualification、topology、allocation candidate | candidate 不代表 wire-approved address |
| Build 失敗 | CMake preset、toolchain、include path、linker | 不覆寫 CubeMX 生成檔來掩蓋錯誤 |

先保存現場 log、commit、配置及錯誤狀態，再縮小重現範圍。
