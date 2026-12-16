# 開發環境

Windows：STM32CubeMX、STM32CubeCLT 1.23.0、PowerShell、Git；Ubuntu：gcc、arm-none-eabi-gcc、cmake、ninja、python3、git、sha256sum、timeout。

Repo Windows `$env:USERPROFILE\Desktop\Arete-ORv3-PMM`；Ubuntu `$HOME/Arete-ORv3-PMM`。Firmware 子目錄 `Arete-ORv3-PowerX`。Workspace 在 repo 外，Windows Desktop `Arete-ORv3-PMM-Workspace`；共享 Z:\Arete-ORv3-PMM-Workspace 對應 Ubuntu `$HOME/share/Arete-ORv3-PMM-Workspace`。

```bash
git --version; gcc --version; arm-none-eabi-gcc --version
cmake --version; ninja --version; python3 --version
```

Windows-first：修改/驗證、commit/push 後 Ubuntu 同 commit 驗證；不使用 SCP。工具版本需記錄，不保證跨平台 BIN bit-identical。
