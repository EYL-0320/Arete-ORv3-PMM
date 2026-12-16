# Core/Src/stm32h5xx_hal_msp.c

此頁為目前配置的配置摘要。修改前須確認 CubeMX 生成區、USER CODE 區、linker 與 BSP 的一致性。配置不等於實體量測結果。

## 關鍵配置

完整設定請參考同名 Repository 檔案。

## 初始化與依賴索引

`HAL_ADC_MspDeInit`, `HAL_ADC_MspInit`, `HAL_DMA_ConfigChannelAttributes`, `HAL_DMA_DeInit`, `HAL_DMA_Init`, `HAL_GPIO_DeInit`, `HAL_GPIO_Init`, `HAL_I2C_MspDeInit`, `HAL_I2C_MspInit`, `HAL_MspInit`, `HAL_NVIC_DisableIRQ`, `HAL_NVIC_EnableIRQ`, `HAL_NVIC_SetPriority`, `HAL_RCCEx_PeriphCLKConfig`, `HAL_TIM_Base_MspDeInit`, `HAL_TIM_Base_MspInit`, `HAL_UART_MspDeInit`, `HAL_UART_MspInit`

限制：靜態配置不代表硬體量測或重新編譯結果。
