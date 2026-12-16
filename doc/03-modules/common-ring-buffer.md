# Common Ring Buffer

來源 `Common/Inc/ring_buffer.h`、`Common/Src/ring_buffer.c`。caller-provided storage，FIFO、任意非零容量、可使用完整容量；partial read/write 回傳實際數量，滿時不覆寫舊資料。Peek 不消耗，Reset 清除狀態。無 HAL、malloc；main context only，不保證 thread/ISR safe，不允許任意 buffer alias。

API：RingBuffer_Init、Reset、GetCapacity、GetUsed、GetFree、IsEmpty、IsFull、Write、Read、Peek（完整名稱及參數以 header 為準）。

測試：空/滿、capacity 1、非 2 次方、wrap、partial、peek、invalid inputs、reference model。Phase04 R3 六組各 18 cases / 210300 assertions，共 1261800 assertions。使用 [Native guide](../05-testing/native-test-guide.md)。
