# Git Workflow

```bash
git status --short
git branch --show-current
git rev-parse HEAD 'HEAD^{tree}'
git diff --check
```
只 stage 預期檔案，review `git diff --cached`、`git diff --cached --check`，再 commit。Push feature branch 前確認 remote 與權限；Ubuntu fetch 後 `git pull --ff-only`（確認分支及 clean tree）。不 force push、不 reset --hard、不 clean -fd、不重建舊 tag。

文件 commit 與 firmware candidate 分離；新 commit 應記錄 parent、diff scope、source unchanged，不冒稱新版本重新通過 372 tests。正式 release 需另行核准。
