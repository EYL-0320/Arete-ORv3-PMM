# 限制與未完成事項

| 項目 | 狀態 / 解除條件 |
|---|---|
| Daisy wire | 正式 frame、CRC、allocation、relay、timing、vectors 待核准 |
| Daisy A/B | production integration、GPIO provider、freshness 待完成 |
| Modbus provider | wire timing/loss、TX ownership、turnaround 待驗證 |
| Device drivers / data model | 尚未完成產品功能 |
| Flash | HW access disabled，option bytes 未確認 |
| Hardware | 未完成實板驗證 |
| Build reproducibility | Windows/Ubuntu BIN 不同，不宣稱 bit-identical |
| Release | Phase04 candidate，非正式 v0.4.0 |

規格來源：Arete PSU Modbus Rev1.5、HPR V2 Rev1.7/1.9、PMM 規格整理。Rev1.9 §4.6/§7 item28 仍指向獨立 PMM communication spec；不能以示意資料補齊。正式版本衝突需由規格 owner 確認。
