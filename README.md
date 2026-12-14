# 師大日常
在 macOS 開啟 `start.command`，再前往 http://127.0.0.1:8787 。也可以在本資料夾執行 `./start.command`。編譯使用 Xcode Command Line Tools 的 cc、系統 SQLite 與 CommonCrypto。按 Ctrl+C 停止。帳號及紀錄保存在 data/daily.sqlite，重新啟動後可繼續使用。

server.c 提供限本機的 HTTP 服務，backend.c 負責帳號、工作階段與 SQLite 資料操作，web 目錄包含桌機及手機版前端。建議先註冊自己的帳號。手機尺寸可在電腦瀏覽器的響應式預覽中查看。美食地圖與導航需網路，步行分鐘與預算是展示估算。

## C 核心程式

`backend.c` 接收 JSON 請求，`src/database.c` 操作 SQLite。登入、師大助手、課表、失物招領、報告、校車和地圖分別由 `src/` 中的功能模組處理。各分支檔案見 BRANCHES.md。編譯時請使用 start.command，需同時編譯 backend.c 和 src/*.c。

`src/views.c` 依頁面產生首頁、登入註冊表單、課表、公告與分組看板的 HTML。`src/campus-bus.c` 產生校車班次面板和時刻表。

`src/forms.c` 依登入身分產生新增及編輯表單，`src/group-page.c` 處理專案選擇與邀請畫面，`src/food-page.c` 依餐點、預算及步行時間篩選推薦店家。

瀏覽器取得定位、讀取圖磚和繪圖。附近搜尋將定位與圖磚中的候選店家名稱、類別及座標傳給 `src/food-map.c`，與本機清單合併去重，再計算球面距離、依半徑過濾及排序。校車班表沿用 115 學年度資料。

## 師大助手

開啟 `#ai`。校園快查免登入，使用字元雙連詞相似度及站內資料。師大助手支援日常聊天與校務問答，可直接切換話題。只有臺師大相關問題會附上對應校方連結。此模式須登入並設定 OpenAI API 金鑰，採用 Responses API、gpt-5.4-mini、store=false。無即時上網。僅傳送本次問題和此模式最近三輪對話（最多 3000 字），不自動附帶帳號、課表或公告。切換模式或離開頁面即清除前端對話。

在 Render 的 ntnu-daily → Environment 新增 `OPENAI_API_KEY`，儲存並重新部署。本機可在啟動前設定同名環境變數，編譯需 libcurl。請勿貼入程式、前端或 Git。API 另計費，請設定專案預算提醒並監看用量。每題上限 800 字，輸出最多 800 tokens。SQLite 僅記錄請求時間和帳號編號作為用量計數，每帳號每 24 小時 15 次、全站每 24 小時 100 次、每分鐘 10 次，包含上游失敗的請求。免費 Render 的本機資料與計數可能隨休眠、重新部署或重啟清除，無法當作硬性帳單上限。
