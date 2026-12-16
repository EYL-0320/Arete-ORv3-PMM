# 測試與驗收

本章集中說明測試方法與驗收條件，不代表本次已執行測試。

| 模組 | 測試方法 | 驗收標準 |
|---|---|---|
| Ring Buffer | Native：空、滿、環回、隨機讀寫 | FIFO 順序正確；長度不超過容量；Peek 不消耗資料 |
| UART Transport | Mock：RX/TX、timeout、abort、tracked TX | Token 正確對應；逾時與錯誤可辨識；未確認停止前不得重用 staging buffer |
| Application | Mock：初始化與週期處理 | 初始化與 main loop 順序符合設計 |
| Modbus RTU | Native：codec、binding、runtime、異常回應 | CRC、長度、交易狀態及 timeout 符合 API 契約 |
| Daisy Chain | Native：identity、topology、allocation、runtime | 無效輸入拒絕；候選位址不視為正式有效位址 |
| 硬體整合 | 實體 UART、RS485、DMA、Flash 驗證 | 依核准硬體測試計畫確認時序、方向控制、資料完整性與復原 |

## 驗證方式

- Native O0/O2：確認不同最佳化設定下的功能一致性。
- ASAN/UBSAN：檢查記憶體及未定義行為；不能取代實體硬體驗證。
- ARM Build：確認 Debug/Release 編譯與連結。
- 硬體測試須獨立核准；本文件不授權自動 UART TX 或 Flash 寫入。
