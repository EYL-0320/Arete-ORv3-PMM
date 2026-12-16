# 測試策略

分層：native unit（純 C / mock）→ integration / regression → ARM Debug/Release → 實板（待核准）。六配置 NATIVE_O0、NATIVE_O2、ASAN_O1、UBSAN_O1、COMBINED_O1、COMBINED_O2；ABC 使用歷史三配置。保留 exact compiler flags、case ID、timeout、exit code、sanitizer log。

每份 report 包含時間、branch/commit/tree、工具版本、命令、PASS/FAIL、SHA256；不重試掩蓋失敗。空 log 可是合法成功，需依 suite oracle 判定。manifest 排除自身，驗證檔案清單及四份備份。

歷史 regression 372 次 execution，不等於 372 個獨立需求，也不等於全產品 coverage。
