# 交接與閱讀順序

先讀 [Project](../01-project/project-overview.md)、[Status](../01-project/development-status.md)、[Architecture](../02-architecture/system-architecture.md)、[Hardware](../02-architecture/hardware-resources.md)，再讀各 module、build/test、backup/limitations。

交接必備：Git repo/branch/commit、Workspace packages/reports/scripts、正式規格與線路圖、工具版本、共享磁碟權限。先確認 clean tree 和 baseline，依 [Recovery](baseline-and-recovery.md) 還原至新目錄；不覆寫現有 repo。

接續工作：核對核准 Roadmap，選不依賴未定 Daisy wire 的功能；不重做已完成測試。新增功能才規劃相應 regression。文件與程式變更同步更新；歷史證據不可覆寫。
