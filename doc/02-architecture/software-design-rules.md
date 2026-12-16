# 軟體設計規範

- C11、靜態記憶體、明確 context ownership；main-only API 不得由 ISR 呼叫。
- ISR 僅發布必要 metadata；短 critical section 保存/恢復 PRIMASK，避免在關中斷期間阻塞等待 SysTick。
- 時間使用 unsigned subtraction；明確 wraparound 及 timeout 邊界，不能以 UART IDLE 代替 Modbus t3.5。
- 不自動重送部分已傳輸資料；錯誤應可觀察、明確復原。
- CubeMX USER CODE 區保留；不擅改 ADC/GPDMA/Flash/IOC。CMake 明確列入 sources/includes。
- 不以 linker GC 後 symbol 缺失判斷未編譯；檢查 compile database/object/map。
- 每次改動先確認 Git baseline，最小修改、測試、SHA256、備份；禁止 force push 或破壞性 reset。
- 不將 mock/native PASS 當成硬體驗證。
