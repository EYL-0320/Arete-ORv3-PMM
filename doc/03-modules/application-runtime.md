# Application Runtime

來源 `App/Inc`、`App/Src/app_main.c`。App_Init 建立基礎管理框架；App_Process 依序 BSP Board → UART Transport → Device Manager，保留 ADC service。此層尚未實作完整 PMM 業務邏輯。

測試以 mock BSP、Device Manager、HAL 驗證初始化及 process 行為。六組配置各四個案例，24 executions。成功標記 `APP-<number>=PASS` 與 `APP_TEST_RESULT=PASS`，不可誤用 `TEST_PASS=`；R5-R2 已修正歷史比對。
