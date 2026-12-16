# Arete-ORv3-PowerX.ioc

此頁為目前配置的配置摘要。修改前須確認 CubeMX 生成區、USER CODE 區、linker 與 BSP 的一致性。配置不等於實體量測結果。

## 關鍵配置

| 設定或宣告 |
| --- |
| Mcu.Name=STM32H563ZITx |
| Mcu.Package=LQFP144 |
| NVIC.ADC1_IRQn=true\:7\:0\:true\:false\:true\:true\:true\:true |
| NVIC.BusFault_IRQn=true\:0\:0\:false\:false\:true\:false\:false\:false |
| NVIC.DebugMonitor_IRQn=true\:0\:0\:false\:false\:true\:false\:false\:false |
| NVIC.GPDMA1_Channel0_IRQn=true\:5\:0\:true\:false\:true\:false\:true\:true |
| NVIC.GPDMA1_Channel1_IRQn=true\:5\:0\:true\:false\:true\:false\:true\:true |
| NVIC.GPDMA1_Channel2_IRQn=true\:5\:0\:true\:false\:true\:false\:true\:true |
| NVIC.GPDMA1_Channel3_IRQn=true\:5\:0\:true\:false\:true\:false\:true\:true |
| NVIC.GPDMA1_Channel4_IRQn=true\:7\:0\:true\:false\:true\:false\:true\:true |
| NVIC.HardFault_IRQn=true\:0\:0\:false\:false\:true\:false\:false\:false |
| NVIC.MemoryManagement_IRQn=true\:0\:0\:false\:false\:true\:false\:false\:false |
| NVIC.NonMaskableInt_IRQn=true\:0\:0\:false\:false\:true\:false\:false\:false |
| NVIC.PendSV_IRQn=true\:0\:0\:false\:false\:true\:false\:false\:false |
| NVIC.SVCall_IRQn=true\:0\:0\:false\:false\:true\:false\:false\:false |
| NVIC.SysTick_IRQn=true\:15\:0\:false\:false\:true\:false\:true\:false |
| NVIC.USART1_IRQn=true\:5\:0\:true\:false\:true\:true\:true\:true |
| NVIC.USART2_IRQn=true\:6\:0\:true\:false\:true\:true\:true\:true |
| NVIC.USART3_IRQn=true\:5\:0\:true\:false\:true\:true\:true\:true |
| NVIC.UsageFault_IRQn=true\:0\:0\:false\:false\:true\:false\:false\:false |
| RCC.HCLKFreq_Value=32000000 |
| RCC.SYSCLKFreq_VALUE=32000000 |
| USART2.BaudRate=9600 |
| USART3.Parity=PARITY_EVEN |
| USART3.WordLength=WORDLENGTH_9B |

## 初始化與依賴索引

依原始配置檔與 CMake target 確認。

限制：靜態配置不代表硬體量測或重新編譯結果。
