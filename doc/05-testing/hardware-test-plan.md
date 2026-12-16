# Hardware Test Plan（待執行）

此文件是未核准執行的測試計畫，不是 PASS 報告。

| 項目 | 驗證目標 |
|---|---|
| SWD / boot | probe、reset、clock、初始化診斷 |
| USART1/3 RS485 | baud/parity、DE、TC、turnaround、loss、timeout、abort |
| USART2 Daisy | GPIO A2/ID 真實電位、正式 frame、relay、hot swap |
| ADC / I2C / GPIO | calibration、rank/pin、實際裝置、fault |
| Flash | option bytes、bank mapping、保護、授權後才做擦寫 |
| End-to-end | 上游請求、下游 PSU/BBU、data model、fault/recovery |

前置：核准板版次、線路圖、電源安全、正式協定、測試設備及測試向量。先被動量測；未授權不燒錄、不自動 TX、不修改 option bytes。記錄板序號、工具、waveform、預期/實際結果及異常。
