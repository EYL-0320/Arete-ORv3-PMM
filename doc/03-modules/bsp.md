# BSP Layer

位置：`Arete-ORv3-PowerX/BSP/Inc`、`BSP/Src`。Board Init 順序 Timer → UART → I2C → GPIO → ADC → Flash；記錄首個初始化錯誤，Board Process service ADC。

UART mapping 封裝三個 port，BSP_UART_Init / IsAvailable / GetHandle / GetPort / GetBaudRate；非同步操作由後續 Transport 使用。Timer 提供 GetUs、GetElapsedUs、IsExpired。I2C 預設 timeout 50 ms / trials 3（早期基準）；ADC 12 ranks、12-bit、one-shot DMA、5000 us timeout；GPIO 處理 present/alert active low、ISH missing active high。Flash guarded API 不代表已驗證寫入。

測試：01H native O0/O2 各 74 assertions（歷史），ARM Debug/Release；實板需另外核對 I2C、ADC、GPIO、DE、Flash option bytes。
