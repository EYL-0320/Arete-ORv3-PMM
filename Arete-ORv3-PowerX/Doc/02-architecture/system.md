# 系統架構與執行邊界

```mermaid
flowchart TD
 Core --> BSP
 Core --> App
 App --> BSP
 App --> Transport
 App --> Device
 Transport --> Common
 Transport --> BSP
 BSP --> HAL
 Modbus -. 尚未啟用 .-> Transport
 Daisy -. 尚未啟用 .-> App
```

目前採 main loop 與 ISR 事件分離；App_Init 初始化 Transport 與 Device Manager，App_Process 先服務 BSP，再處理 Transport，最後以 HAL tick 驅動 Device Manager。Modbus 和 Daisy 已加入 CMake，但不等同執行期啟用。新增 driver 時先定義 context ownership、初始化失敗策略、port 獨占與復原條件，再接入 Device Manager。禁止將 ISR 當作任意上層 callback 執行環境。

## UART 資料流

```mermaid
sequenceDiagram
 participant H as HAL/IRQ
 participant B as BSP
 participant T as Transport
 participant D as Driver
 H->>B: RX/TX event
 B->>T: Main context consumes event
 T->>T: Ring/staging and state update
 D->>T: Explicit read or submit
```

此圖為責任分層示意，不表示目前存在已啟用的 PSU driver。DMA normal mode 的重新 arm 間隙與 RTU 線上時間仍需硬體驗證。
