# Baseline Backup 與離線還原

Phase04 closure package `04-15b-12-final-closure-20261216-134619-982645958`；manifest SHA256 `29dcda7298102892970688e31d3baa7b273f0b38c36a3694cb8201288c672e2a`；bundle SHA256 `ecf52a7d836162c233095c0606bb601ccea55e99dbab8e03de16ea9515cf185c`。四份備份：local/shared 各 packages/backup。22 entries 不含 manifest。

```bash
set -e
W="$HOME/Arete-ORv3-PMM-Workspace/Phase04"
P="$W/packages/04-15b-12-final-closure-20261216-134619-982645958"
printf '%s  %s\n' 29dcda7298102892970688e31d3baa7b273f0b38c36a3694cb8201288c672e2a "$P/manifest.sha256" | sha256sum --strict -c -
(cd "$P" && sha256sum --strict -c manifest.sha256)
B="$P/git/arete-orv3-pmm-phase04-ab-candidate.bundle"
R="$W/artifacts/manual-restore-$(date +%Y%m%d-%H%M%S-%N)"
GIT_LFS_SKIP_SMUDGE=1 git -c core.autocrlf=false clone -b feature/phase04-daisy-chain "$B" "$R"
test "$(git -C "$R" rev-parse HEAD)" = 7eee12026f999c91ae011dc796ad76c8d5c27da1
git -C "$R" fsck --full
```
原 closure 已驗證 1600 tracked files byte match；此簡易還原指令不重做全部 closure。完整歷史 test artifacts 仍在原 packages，bundle 不包含 repo 外資料。
