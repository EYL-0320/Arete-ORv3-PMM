# 安全與啟用限制

目前 Flash 實體存取、Daisy wire protocol 與自動 TX 的開關以 BSP/config 和 Daisy config 原始碼為準。不得為了驗證文件而修改 option bytes、TrustZone、Flash 或啟動 UART。安全啟動、金鑰生命週期、更新驗證與 rollback policy 需獨立需求與實體驗證，不宣稱已實作。
