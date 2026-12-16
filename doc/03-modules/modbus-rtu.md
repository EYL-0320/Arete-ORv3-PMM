# Modbus RTU

來源 `Protocol/Modbus/Inc`、`Src`。CRC 初值 FFFF、多項式 A001、low byte first；RTU 4–256 bytes，地址 0–247；exception 不允許 broadcast，payload 一 byte。FC03/06/10 client/server，frame assembler、TX guard、binding、RX adapter、client runtime。

Timing：baud >19200 時 t1.5=750 us、t3.5=1750 us；其餘以 bits/baud 向上取整。gap >=t3.5 為 boundary，>t1.5 為 invalid（未達 t3.5）。使用 wrap-safe elapsed。

Provider 未完成：wire timing/loss、stale isolation、TX identity/time、exclusive owner、RS485 turnaround、DMA rearm、App integration。不可把 capability assertion 當成實體證據。無自動 retry。

PSU Rev1.5 是 USART3 規格，不是 Daisy；115200 8E1 或 8N2、PSU 0x80–85、broadcast Unix time 0090/91（版本需確認），其他 register/FC 依核准 map，未實作項目不得宣稱支援。

測試 ABC 30、I1 48、I2 66；部分成功案例無 stdout，以 exit code、sanitizer、歷史輸出完整比對判斷。
