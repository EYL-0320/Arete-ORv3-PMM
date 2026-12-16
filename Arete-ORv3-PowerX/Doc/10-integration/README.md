# 跨模組整合

目前 App 已驅動 BSP、UART Transport 與 Device Manager；Modbus/Daisy 尚未接入執行期。以下是未來整合順序，不是已實作功能。

```mermaid
sequenceDiagram
 participant A as App / Driver
 participant R as Modbus Runtime
 participant T as UART Transport
 A->>R: Begin (prepare only)
 A->>T: Explicit submit
 T-->>A: TX completion + token
 A->>R: CompleteTx
 A->>R: AcceptResponse / Process
```

先確認 port 獨占、時間來源、RX loss/stale isolation、RS485 turnaround，再接入 driver；提交不明確時 invalidate，不自動重送。Daisy 位址候選不可直接用於 production。
