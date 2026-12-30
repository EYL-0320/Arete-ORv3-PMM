# PMM FreeRTOS 移植 — STM32H563

## 1. 版本與範圍

以使用者提供的 Arete-ORv3-PMM.7z 完整工作樹內容為準；壓縮檔 Git HEAD 位於 feature/phase04-daisy-chain，commit 08c980542efecb18dd249b05dec3530a73b891d3。既有 Doc/01-project/baseline.md 記錄較早的文件基準，未重新宣告為官方 Git baseline。本移植是獨立工作副本，未推送 Git、未打 tag。原始 .7z 未改動。

- FreeRTOS-Kernel V11.1.0，commit dbf70559b27d39c1fdb68dfb9a32140b6a6777a0，MIT license。
- Vendor 來源：https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/V11.1.0
- 使用官方 CMake 與 GCC_ARM_CM33_NTZ_NONSECURE port；附入 upstream 已追蹤的 kernel 檔案，其他架構的可選 Git submodule 不需取得，離線可編譯本目標。
- 保留既有 CubeMX IOC、STM32 HAL、BSP、Flash layout、Transport、Modbus、Daisy Chain、Device Manager 的配置和功能狀態。禁止自動 UART RX/TX 啟動；未新增實體設備探測、傳輸或 Flash 寫入動作。
- FreeRTOS 預設啟用，亦可透過 CMake PMM_USE_FREERTOS=OFF 完整回復原裸機模式。
- 目前為 RTOS foundation：一個應用 Task + Idle Task，尚未將通訊與設備功能拆成多 Task，未宣告量產或硬體驗證完成。

## 2. 架構

```mermaid
flowchart TD
    A[Reset / startup] --> B[MPU / HAL / Clock / MX peripheral init]
    B --> C[BSP_Board_Init]
    C --> D[PMM_RTOS_Start]
    D --> E[xTaskCreateStatic — PMM_App]
    E --> F[vTaskStartScheduler]
    F --> G[SVC restores first task]
    G --> H[PMM_App: App_Init once]
    H --> I[App_Process]
    I --> J[BSP_Board_Process / UART_Transport_Process / Device_Manager_Process]
    J --> K[vTaskDelay 1 tick]
    K --> I
    F --> L[Idle task]
    M[SysTick 1 kHz] --> N[RTOS tick / ready list]
    N --> O[PendSV context switch]
    P[TIM6 1 ms] --> Q[HAL_IncTick]
    R[TIM2 1 MHz] --> S[Existing BSP microsecond timer]
```

`App_Process()` 原本在 main while loop 反覆執行，現在由 PMM_App 獨佔應用狀態。Task 每次處理後呼叫 `vTaskDelay(1)` 給 Idle 執行機會；不代表精準固定 1 ms 週期，處理時間和排程抖動仍需實測。禁止把 Modbus RTU t1.5/t3.5 的微秒判斷替換成 RTOS tick。原始 Modbus protocol 與 Daisy Chain runtime 仍依基準未由 Application 主動啟動。

## 3. FreeRTOS 配置

| 項目 | 設定 |
|---|---|
| CPU | Cortex-M33，H563，現有 32 MHz 系統時鐘 |
| Port | GCC_ARM_CM33_NTZ_NONSECURE |
| TrustZone | configENABLE_TRUSTZONE=0；configRUN_FREERTOS_SECURE_ONLY=1 使初始 EXC_RETURN 為 0xFFFFFFFD；並非啟用 TrustZone |
| FPU | configENABLE_FPU=1，與原本 hard-float ABI 相符 |
| MPU | configENABLE_MPU=0（kernel 不做 task-level MPU 隔離；仍保留原本 main 的 MPU 配置） |
| Scheduler | Preemptive；time slicing on；5 級優先級（0–4） |
| Tick | SysTick，1000 Hz，32-bit；tickless idle 關閉 |
| PMM_App | priority 2；1024 words = 4096 B stack |
| Idle | priority 0；256 words = 1024 B stack |
| TCB | 每一個 84 B（此 build 的 ELF symbol 實測） |
| Memory | Static only；沒有 heap_x、pvPortMalloc/vPortFree；不啟用 software timer task |
| 偵錯 | configASSERT、stack overflow hook、stack high-water mark |
| libc | 暫無 newlib per-task reentrancy；不要在未保護的多個 tasks 共用非 reentrant API |

Task stack 由獨立靜態陣列配置，向低位址成長；TCB 維護保存的 stack pointer、priority、list item 等。切換時 CPU 自動堆疊 R0–R3、R12、LR、PC、xPSR；核心 port 保存 R4–R11、EXC_RETURN 及 PSPLIM；FPU 活躍時硬體處理基本浮點堆疊，port 額外保存需要的 S16–S31。Thread mode task 用 PSP，exception handler 使用 MSP（原 linker stack 預留 1 KiB）；初始 task 使用 SVC 恢復，後續切換用 PendSV。這些 stack 大小是移植起始值，還未用板上 worst-case call depth 或 nested ISR 壓力測量確認。

## 4. 中斷與計時器

| 資源 | 原本 | 移植後（RTOS on） |
|---|---|---|
| SysTick | HAL 1 ms | FreeRTOS 1 ms |
| TIM2 | BSP 1 MHz | 不變 |
| TIM6 | 未使用 | HAL 1 ms，獨立 timer，NVIC priority 4 |
| SVC / PendSV | Cube 生成空 handler | FreeRTOS port 直接提供 |
| GPDMA 0–3 / USART1,3 | priority 5 | 不變 |
| USART2 | priority 6 | 不變 |
| ADC1 / GPDMA4 | priority 7 | 不變 |
| PendSV / SysTick | — | priority 15 |

NVIC priority 0 最急、15 最低；configMAX_SYSCALL_INTERRUPT_PRIORITY=0x50（5 << 4）。若未來 ISR 需要通知 Task，必須在 priority 5–15 使用 FreeRTOS xxxFromISR API，並依 API 使用 portYIELD_FROM_ISR。priority 4 的 TIM6 ISR 僅執行 HAL_IncTick，禁止呼叫 RTOS API。既有 ISR 無需調整。

HAL timebase 用 TIM6，不和 FreeRTOS SysTick 共同累加；目前依現有 APB1 divider=1 運作，若變更 RCC clock tree，HAL_InitTick 會拒絕非預期 APB1 divider，必須重新計算 timer clock。支援現有 1ms tick，未驗證其他 HAL tick frequency。1ms HAL tick 在長時間全域遮罩 IRQ 後有可能流失；Flash erase、長臨界區和通訊延遲仍待硬體資格驗證。

## 5. 檔案異動

| 路徑 | 說明 |
|---|---|
| Middlewares/Third_Party/FreeRTOS-Kernel/ | 官方核心來源和 license |
| RTOS/Inc/FreeRTOSConfig.h | RTOS 配置 |
| RTOS/Inc/pmm_rtos.h | 啟動 API 以及 SWD 可讀診斷 |
| RTOS/Src/pmm_rtos.c | 靜態 App/Idle stack、TCB、Scheduler 啟動、hooks |
| RTOS/Src/pmm_hal_timebase.c | TIM6 HAL_InitTick/ISR/suspend/resume 實作 |
| RTOS/KERNEL_VERSION.txt | 版本鎖定 |
| RTOS/tools/verify_elf.py | 驗證 ELF vector、核心符號與 stack 配置 |
| CMakeLists.txt | PMM_USE_FREERTOS、官方核心建置與編譯定義 |
| Core/Src/main.c | RTOS啟動分支，HAL_Init 失敗檢查 |
| Core/Src/stm32h5xx_it.c | RTOS 開啟時排除 Cube 的 SVC/PendSV/SysTick handler，避免重複定義 |
| Core/Inc/stm32h5xx_hal_conf.h | RTOS 模式 HAL tick priority 設為 4 |

**CubeMX 注意：** 本次不修改 IOC、不在 CubeMX 啟用 Middleware/CMSIS-RTOS，也不新增 TIM6 到 IOC；它屬於 CMake 管理的專用資源。不要在 CubeMX 另啟用 FreeRTOS 或 TIM6，否則會有重複 timer/handler。未來重新 Generate Code 前先建立 Git backup；重新檢查上表 Core/Inc、Core/Src 的手動條件式，以及 STM32_Drivers compile definition。重新 Generate Code 後一定要再走 Debug/Release + bare-metal 測試。

## 6. Windows / Ubuntu 建置

先解壓到**新目錄**，不直接覆蓋原本 Git repository。預設已有現有專案的 GNU Arm toolchain、CMake >=3.22、Ninja、Python 3。從解壓後 Arete-ORv3-PMM/Arete-ORv3-PowerX 目錄執行；四個 build 資料夾彼此獨立。

### Windows PowerShell

```powershell
& {
    $ErrorActionPreference = "Stop"
    foreach ($cmd in @("cmake", "ninja", "arm-none-eabi-gcc", "arm-none-eabi-nm", "arm-none-eabi-objcopy", "python")) {
        Get-Command $cmd -ErrorAction Stop | Out-Null
    }
    foreach ($mode in @("ON", "OFF")) {
        foreach ($cfg in @("Debug", "Release")) {
            $dir = "build/freertos-$mode-$cfg"
            cmake --preset $cfg -B $dir "-DPMM_USE_FREERTOS=$mode"
            if ($LASTEXITCODE -ne 0) { throw "Configure failed: $dir" }
            cmake --build $dir --clean-first --parallel
            if ($LASTEXITCODE -ne 0) { throw "Build failed: $dir" }
            $elf = Join-Path $dir "Arete-ORv3-PowerX.elf"
            arm-none-eabi-size $elf
            if ($LASTEXITCODE -ne 0) { throw "Size failed: $dir" }
            $verifyMode = if ($mode -eq "ON") { "rtos" } else { "bare" }
            python RTOS/tools/verify_elf.py $elf --mode $verifyMode
            if ($LASTEXITCODE -ne 0) { throw "ELF verification failed: $dir" }
            Get-FileHash (Join-Path $dir "Arete-ORv3-PowerX.bin") -Algorithm SHA256
        }
    }
}
```

### Ubuntu Bash

```bash
(
    set -euo pipefail
    for cmd in cmake ninja arm-none-eabi-gcc arm-none-eabi-nm arm-none-eabi-objcopy python3; do
        command -v "$cmd"
    done
    for mode in ON OFF; do
        for cfg in Debug Release; do
            dir="build/freertos-$mode-$cfg"
            cmake --preset "$cfg" -B "$dir" -DPMM_USE_FREERTOS="$mode"
            cmake --build "$dir" --clean-first --parallel
            arm-none-eabi-size "$dir/Arete-ORv3-PowerX.elf"
            verify_mode=bare
            if [ "$mode" = ON ]; then verify_mode=rtos; fi
            python3 RTOS/tools/verify_elf.py "$dir/Arete-ORv3-PowerX.elf" --mode "$verify_mode"
            sha256sum "$dir/Arete-ORv3-PowerX.bin"
        done
    done
)
```

不同機器或工具鏈版本的 bin hash 不必然完全相同；應比較相同 commit、工具版本、build flags。

## 7. 實機驗證（下一階段，尚未執行）

先完成上述 Windows/Ubuntu build；再用 SWD debug（需使用者確認接線、目標供電與硬體測試許可）。建置通過不代表板上 scheduler 已啟動。

1. Breakpoint：main、PMM_RTOS_Start、vTaskStartScheduler、SVC_Handler、app_task、PendSV_Handler。檢查 PC、PSP、MSP、PSPLIM、CONTROL、xPSR、BASEPRI。
2. 觀察 `pmm_rtos_state` 等於 PMM_RTOS_RUNNING（2），`pmm_rtos_loop_count` 持續增加；非 2 表示尚未正常運作。
3. 分別確認 `uwTick` (HAL TIM6) 與 `xTickCount` (FreeRTOS SysTick) 持續增加，兩者在正常無長中斷遮罩下應約每秒 +1000；不是同一計數器。
4. `pmm_rtos_stack_free_words` 為 high-water mark（以 word 為單位）；檢查 SRAM、PSPLIM、MSP 空間與最壞情況堆疊。必要時增加 stack。
5. 檢查 `pmm_rtos_fault_line`、`pmm_rtos_fault_file`、HardFault、SHCSR、CFSR、HFSR；狀態 5/6 分別是 assert/stack overflow。
6. 確認 UART 不會自動收發，TIM2 的微秒計時與 DMA IRQ 行為不變。再獨立規劃 RS485/Modbus、Daisy Chain 硬體測試。

下一階段建議逐步建立 UART owner task，使用 FromISR notification 喚醒，後續再分離 Device/ADC task、Protocol task；禁止同時多 Task 直接存取同一個 UART HAL handle、DMA buffer 或 Flash。先確認 ownership、同步方式、資源生命週期、stack 及 worst-case latency，再啟用。
