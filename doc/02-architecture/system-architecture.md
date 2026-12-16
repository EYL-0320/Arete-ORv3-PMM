# 系統架構與資料流

```mermaid
flowchart TD
 App[App Runtime] --> DM[Device Manager]
 DM -. 未整合 .-> Dev[Future PSU / BBU Drivers]
 Dev -.-> MB[Modbus RTU]
 MB -. provider 待整合 .-> T[UART Transport]
 App --> T
 App --> Board[BSP Board Process]
 T --> BSP[BSP UART]
 Board --> HAL[HAL / CMSIS]
 BSP --> HAL
 HAL --> MCU[STM32H563]
 GPIO[GPIO Provider 待整合] -.-> A[Daisy A: Identity / Node / Monitor / Runtime]
 A -. 待整合 .-> B[Daisy B: Address / Topology / Allocation / Runtime]
 B -.-> Wire[Wire Protocol 待核准]
```

實線表示已建立的主要軟體責任關係；虛線表示規劃或尚未完成 production integration，不代表實際 call graph。

App 每輪先 BSP Board Process（含 ADC），再 UART Transport，最後 Device Manager。ISR 發布事件，main context 消費；協定層不直接操作 HAL。Modbus 的 RX/TX provider 尚需滿足 wire timing、loss、ownership 等條件。Daisy A/B 不會自動發送或啟用正式位址。
