# Core/Src/main.c

此頁為目前配置的配置摘要。修改前須確認 CubeMX 生成區、USER CODE 區、linker 與 BSP 的一致性。配置不等於實體量測結果。

## 關鍵配置

完整設定請參考同名 Repository 檔案。

## 初始化與依賴索引

`App_Init`, `App_Process`, `BSP_Board_Init`, `HAL_ADC_ConfigChannel`, `HAL_ADC_Init`, `HAL_GPIO_Init`, `HAL_I2CEx_ConfigAnalogFilter`, `HAL_I2CEx_ConfigDigitalFilter`, `HAL_I2C_Init`, `HAL_ICACHE_ConfigAssociativityMode`, `HAL_ICACHE_Enable`, `HAL_Init`, `HAL_MPU_ConfigMemoryAttributes`, `HAL_MPU_ConfigRegion`, `HAL_MPU_Disable`, `HAL_MPU_Enable`, `HAL_NVIC_EnableIRQ`, `HAL_NVIC_SetPriority`, `HAL_RCC_ClockConfig`, `HAL_RCC_OscConfig`, `HAL_RS485Ex_Init`, `HAL_TIMEx_MasterConfigSynchronization`, `HAL_TIM_Base_Init`, `HAL_TIM_ConfigClockSource`, `HAL_UARTEx_DisableFifoMode`, `HAL_UARTEx_SetRxFifoThreshold`, `HAL_UARTEx_SetTxFifoThreshold`, `HAL_UART_Init`, `MX_ADC1_Init`, `MX_GPDMA1_Init`, `MX_GPIO_Init`, `MX_I2C1_Init`, `MX_I2C2_Init`, `MX_ICACHE_Init`, `MX_TIM2_Init`, `MX_USART1_UART_Init`, `MX_USART2_UART_Init`, `MX_USART3_UART_Init`

限制：靜態配置不代表硬體量測或重新編譯結果。
