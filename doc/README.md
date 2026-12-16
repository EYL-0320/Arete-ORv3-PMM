# Arete ORv3 PMM 技術文件中心

文件基準：Phase04 A/B Software Candidate，2026-12-16。此文件集根據歷史開發交接、驗證報告與已知設計整理；未直接讀取目前 Git working tree，API signature 與最新實作以 repo header/source 為準。未完成的產品功能以規劃標示。

## 文件索引
- [開發狀態與版本](01-project/development-status.md)
- [專案概述](01-project/project-overview.md)
- [硬體資源與周邊配置](02-architecture/hardware-resources.md)
- [軟體設計規範](02-architecture/software-design-rules.md)
- [系統架構與資料流](02-architecture/system-architecture.md)
- [Application Runtime](03-modules/application-runtime.md)
- [BSP Layer](03-modules/bsp.md)
- [Common Ring Buffer](03-modules/common-ring-buffer.md)
- [Daisy Chain A/B](03-modules/daisy-chain.md)
- [Device Manager](03-modules/device-manager.md)
- [Modbus RTU](03-modules/modbus-rtu.md)
- [UART Transport](03-modules/uart-transport.md)
- [Firmware Build](04-development/build-guide.md)
- [開發環境](04-development/development-environment.md)
- [Git Workflow](04-development/git-workflow.md)
- [Hardware Test Plan（待執行）](05-testing/hardware-test-plan.md)
- [Native Test 操作指南](05-testing/native-test-guide.md)
- [Regression Matrix](05-testing/regression-test-matrix.md)
- [測試策略](05-testing/testing-strategy.md)
- [Baseline Backup 與離線還原](06-maintenance/baseline-and-recovery.md)
- [交接與閱讀順序](06-maintenance/handover-guide.md)
- [限制與未完成事項](06-maintenance/known-limitations.md)

## 維護

每次功能變更同步更新相關 Markdown，記錄驗證基準及限制。歷史報告與正式規格保留於授權 Workspace，不將大型 artifacts 或私有規格複製入 Git。
