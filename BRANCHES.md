# 四人分工與分支上傳清單

每一列列出該分支負責的完整相對路徑。上傳時保留目錄層級。共用程式由 A 上傳一次，其他人只提交自己功能的檔案。

| 組員 | GitHub 分支 | 上傳檔案 |
|---|---|---|
| A | `chore/project-setup` | `server.c`、`backend.c`、`src/daily.h`、`src/ui.h`、`src/views.c`、`src/forms.c`、`src/database.c`、`src/records.c`、`start.command`、`web/index.html`、`web/core.js`、`web/app.js`、`web/style.css`、`.gitignore`、`.dockerignore`、`Dockerfile`、`render.yaml`、`deploy/apache.conf`、`deploy/start.sh`、`README.md`、`BRANCHES.md` |
| A | `feature/auth` | `src/auth.c`、`web/features/auth.js` |
| B | `feature/campus-ai` | `web/features/assistant.js` |
| B | `feature/timetable` | `src/timetable.c` |
| B | `feature/campus-bus` | `src/campus-bus.c`、`web/features/campus-bus.js` |
| C | `feature/food-map` | `src/food-page.c`、`src/food-map.c`、`web/features/food-map.js`、`web/dining.mjs`、`web/campus-dining.json`、`web/vendor/` 裡的全部程式、樣式和授權檔 |
| D | `feature/group-report` | `src/group-page.c`、`src/group-report.c`、`web/features/group-report.js` |
| D | `feature/lost-and-found` | `src/lost-and-found.c`、`web/features/lost-and-found.js` |

## 整合方式

1. 從 GitHub 現有的 main 建立暫時的整合分支，例如 integration/review。四人各自在表中指定的既有分支提交對應路徑，保留儲存庫原有的檔案。
2. 將上述八個分支各開一個 PR 到整合分支。先合併共用架構，再合併七個功能分支。共用入口會載入其他分支提供的模組，完整程式需在所有檔案到齊後測試。
3. 在整合分支執行 `./start.command`，開啟首頁並測試登入、課表、師大專屬 AI、校車、地圖、失物招領與分組報告。確認後再將整合分支合併到 main。

`src/records.c` 共用課表和失物招領的資料操作。表單集中於 `src/forms.c`，課表原有的 JS 檔已移除。`web/style.css` 統一管理配色與響應式排版。若其他組員需要改動共用檔案，先與 A 協調。
上傳請排除 `data/`（帳號與私人資料）、`api/`（本機編譯產物）、`.DS_Store` 和任何環境密鑰。上傳後若啟動腳本失去執行權限，可用 `zsh start.command`。
