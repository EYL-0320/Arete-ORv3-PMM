# Regression Matrix

| Suite | Executions | Phase04 結果 |
|---|---:|---|
| Daisy A/B | 48 | PASS |
| Ring Buffer | 6 | PASS |
| UART Transport | 150 | PASS |
| App Runtime | 24 | PASS |
| Modbus ABC | 30 | PASS |
| Supplemental I1 | 48 | PASS |
| Supplemental I2 | 66 | PASS |
| Total | 372 | PASS |

324 inherited + 48 Daisy。最終 Modbus 144 次，歷史輸出比對及獨立矩陣檢查通過。Closure 30 checks，0 fail，並非新增 30 次 native tests。

證據索引（原始 reports 位於 Phase04/reports/ubuntu）：

- `phase04-15b-01-09-verification-ubuntu-20261216-114801-998168586.txt` — SHA256 `c29c6ec9b99787142f03a69e19f43638b7d9240443040313c116cfbc08d7b202`
- `phase04-15b-10-r3-ring-regression-ubuntu-20261216-115530-440556396.txt` — SHA256 `170e84803cf24a274b0906d2e4225db03c5f46f7a81d93268028625853bdd714`
- `phase04-15b-10-r4-uart-regression-ubuntu-20261216-115719-223739565.txt` — SHA256 `9f0968e25e91bf2bee6e317c1a174599726417568eccf76218e4214543163aaa`
- `phase04-15b-11a-r5-r2-app-regression-ubuntu-20261216-133823-477307470.txt` — SHA256 `c9a8c73da840a452647e12cf0cada5ceb768630acce8c00603bac101aa138db7`
- `phase04-15b-11b-regression-ubuntu-20261216-134341-769198051.txt` — SHA256 `b9cc695154b24e7f1bc1dd06e55d0b831d070cded3537eab393f7d31a1e7febb`
- `phase04-15b-12-final-closure-ubuntu-20261216-134619-982645958.txt` — SHA256 `bd3924994ff566026bb82d4718c0cb27d53c645cf4d7dd1be18181d2d959b81c`
- `phase02b-15g-final-release-ubuntu-20261215-154334-499865096.txt` — SHA256 `b139efcee67745826e24e3f66a98bb99f3211283bf556f3fa7ecc398f2597d4e`
- `phase03-15g-r1-final-release-ubuntu-20261216-090617-911613783.txt` — SHA256 `880a29474388bdd44f9dc60f7717b9c7ab8444dd07828c1e66ca7f0e3bb4dae9`
