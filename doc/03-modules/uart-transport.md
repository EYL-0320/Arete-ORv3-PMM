# UART Transport

來源 `Transport/Inc`、`Transport/Src`（uart_transport.c、uart_transport_event.c、uart_transport_timeout.c、uart_transport_tx_token.c）。USART1/3 ReceiveToIdle DMA、USART2 ReceiveToIdle IT；IDLE/TC 完成區段，HT 不算完成。ISR metadata → main ring → rearm；normal DMA 存在 gap，不能宣稱無遺失。

TX DMA/IT，caller data 複製，staging 至 UART TC 或確認 abort 前不得重用；RS485 方向互斥，不自動重送。64-bit port-scoped local token，不是 wire transaction ID，不跨 reset 持久化。completion timestamp 是 callback/event publication，不是最後 wire bit。

設計 buffer：USART1/3 RX/TX ring 各 1024、staging 各 256；USART2 ring 各 512、staging 各 128；總 payload 6400 bytes（實際容量查 config）。DMA SRAM alignment/cache 條件需維持。

測試：timeout 6、batch01 6、batch02 66、tracked TX 72，共 150。實板需驗證 rearm gap、loss、DE、stale callback、abort、timing。
