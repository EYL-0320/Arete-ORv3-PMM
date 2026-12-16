# Device Manager

來源 `Device/Inc/device_types.h`、`device_config.h`、`device_manager.h`、`Device/Src/device_manager.c`。16 靜態 slots、main context、無 malloc。descriptor 複製，name/context 生命週期由 caller 保證。

狀態 UNREGISTERED → REGISTERED → READY；失敗進 ERROR，明確 Recover；BUSY 保持 READY。依註冊順序 process，故障隔離。Init 可重複呼叫而不清除註冊。

API：Device_Manager_Init、IsInitialized、Register、InitDevice、InitAll、Process、Recover、GetInfo、IsRegistered、GetCount。尚無實際 PSU/BBU driver 註冊。

歷史 02A native 三組各 160 assertions（480）；App regression 不等於完整 Device Manager 測試重跑。
