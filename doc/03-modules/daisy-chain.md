# Daisy Chain A/B

來源 `Protocol/DaisyChain/Inc`、`Src`。A Track：identity、node、monitor、runtime；B Track：address、topology、allocation、address_runtime。

| 模組 | 責任 |
|---|---|
| Identity | Shelf ID 0 PSU、1 BBU；2–7 unknown；A2 high FIRST，low NON_FIRST_CANDIDATE；address INVALID |
| Node | identity bind、變更/invalid fault、reset |
| Monitor | 連續穩定 samples qualification，READY 變更 fault |
| Runtime | sequence、wrap-safe timeout、clock fault、monitor propagation |
| Address | Modbus 1–247、BBU 4-bit 候選值；production validity false |
| Topology | position = PSU count + BBU count，uint16 overflow guard |
| Allocation | synthetic table，unique position/Modbus/BBU，最多 247 entries（非實際 chain 上限） |
| Address Runtime | WAIT_IDENTITY → WAIT_ALLOCATION → CANDIDATE_READY；fault latch/reset |

A/B 尚未 production 串接。main-only、caller 提供 coherent samples、freshness、immutable table；public context 不代表可任意修改。正式 frame/header/length/CRC/byte order/relay/timing/allocation policy 待規格；不得自動 TX。`DAISY_WIRE_PROTOCOL_APPROVED=0U`、`DAISY_AUTOMATIC_TX_ENABLED=0U`。

測試 8 modules ×6 configs =48 executions；涵蓋 exhaustive identity/address、topology overflow、allocation uniqueness、runtime lifecycle、alias/invalid inputs。
