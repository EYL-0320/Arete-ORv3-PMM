# Native Test 操作指南

完整歷史 test source、mock、編譯指令、oracle 在 repo 外的 Phase03/Phase04 packages 和 scripts。新工程師需取得這些備份；只有 Git source 不足以重建完整歷史測試矩陣。

先驗證套件：
```bash
W="$HOME/Arete-ORv3-PMM-Workspace/Phase04"
P="$W/packages/04-15b-11b-regression-20261216-134341-769198051"
(cd "$P" && sha256sum --strict -c manifest.sha256)
find "$P" -type f | sort
cat "$P/artifacts/results.tsv"
```
閱讀 `evidence/verification-script.sh` 及歷史 reports 的實際 GCC command。歷史 script 有固定 commit/path，新增 doc commit 後不得直接執行或移除 baseline guard；應先確認 source equivalence，再建立新 timestamp 的適配 runner，保留原始 script 與 diff。

單一 Ring Buffer smoke test（使用歷史 DE 套件中實際 test source，先列出確認）：
```bash
P="$HOME/Arete-ORv3-PMM-Workspace/Phase03/packages/03-15f-de-regression-20261215-175305-498014733"
(cd "$P" && sha256sum --strict -c manifest.sha256)
find "$P" -type f -iname '*ring*' -print
```
完整可重現的編譯參數見下一節歷史證據索引；不自行猜測 mock/header 路徑。Native 執行不可連接實體 UART/Flash。

### 歷史實際編譯命令（路徑需依環境調整）

```bash
gcc -std=c11 -Wall -Wextra -Werror -g -UNDEBUG -fno-omit-frame-pointer -O0 -I/home/asherL/Arete-ORv3-PMM/Arete-ORv3-PowerX/Common/Inc /home/asherL/Arete-ORv3-PMM/Arete-ORv3-PowerX/Common/Src/ring_buffer.c /home/asherL/Arete-ORv3-PMM-Workspace/Phase04/packages/04-15b-10-r3-ring-regression-20261216-115530-440556396/tests/test_ring_buffer.c -o /home/asherL/Arete-ORv3-PMM-Workspace/Phase04/packages/04-15b-10-r3-ring-regression-20261216-115530-440556396/artifacts/NATIVE_O0/test_ring_buffer
```
