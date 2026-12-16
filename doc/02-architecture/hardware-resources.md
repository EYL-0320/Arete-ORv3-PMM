# 硬體資源與周邊配置

MCU STM32H563ZIT6，Cortex-M33，2 MiB Flash、640 KiB RAM，TrustZone disabled、SWD。以下為軟體配置，不是實測電氣結果。

| Port | Baud / Format | TX / RX | DE | DMA RX/TX | IRQ |
|---|---|---|---|---|---|
| USART1 upstream | 115200 8N1 | PB14/PB15 | PA12 high | CH0/CH1 | 5 |
| USART3 downstream | 115200 8E1 | PB10/PC11 | PD12 high | CH2/CH3 | 5 |
| USART2 Daisy | 9600 8N1 | PA2/PA3 | 無 | IT only | 6 |

USART3 RX 以較新 Phase03 IOC 證據 PC11 為準，舊交接 PC4 已過時。USART2 格式是目前配置，非正式 wire protocol 核准。UART DMA normal、byte；ADC1 CH4 normal halfword、IRQ 7；TIM2 1 MHz 32-bit；ICACHE 1-way、DCACHE disabled。I2C1 shelf / I2C2 board。ADC rank/pin 以現行 IOC 為準。

Flash App `[0x08000000,0x081FC000)`；Storage A/B 各 8 KiB，起址 0x081FC000 / 0x081FE000。`BSP_FLASH_HW_ACCESS_ENABLED=0U`。Bank swap/EDATA/option bytes 尚需實板確認。禁止擅自擦寫。

核對：`git grep -n 'PC11.Signal=USART3_RX' -- '*.ioc'`；查 Core/Src、HAL MSP、IRQ、linker script。
