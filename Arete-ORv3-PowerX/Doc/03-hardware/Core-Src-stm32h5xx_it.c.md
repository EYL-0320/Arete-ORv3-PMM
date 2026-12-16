# Core/Src/stm32h5xx_it.c

此頁為目前配置的配置摘要。修改前須確認 CubeMX 生成區、USER CODE 區、linker 與 BSP 的一致性。配置不等於實體量測結果。

## 關鍵配置

完整設定請參考同名 Repository 檔案。

## 初始化與依賴索引

`HAL_ADC_IRQHandler`, `HAL_DMA_IRQHandler`, `HAL_IncTick`, `HAL_UART_IRQHandler`

限制：靜態配置不代表硬體量測或重新編譯結果。
