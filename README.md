# 師大日常
在 macOS 開啟 `start.command`，再前往 http://127.0.0.1:8787 。也可以在本資料夾執行 `./start.command`。編譯使用 Xcode Command Line Tools 的 cc、系統 SQLite 與 CommonCrypto。按 Ctrl+C 停止。帳號及紀錄保存在 data/daily.sqlite，重新啟動後可繼續使用。

server.c 提供限本機的 HTTP 服務，backend.c 負責帳號、工作階段與 SQLite 資料操作，web 目錄包含桌機及手機版前端。建議先註冊自己的帳號。手機尺寸可在電腦瀏覽器的響應式預覽中查看。美食地圖與導航需網路，步行分鐘與預算是展示估算。

## C 核心程式

`backend.c` 接收 JSON 請求，`src/database.c` 操作 SQLite。登入、師大專屬 AI、課表、失物招領、報告、校車和地圖分別由 `src/` 中的功能模組處理。各分支檔案見 BRANCHES.md。編譯時請使用 start.command，需同時編譯 backend.c 和 src/*.c。

`src/views.c` 依頁面產生首頁、登入註冊表單、課表、公告與分組看板的 HTML。`src/campus-bus.c` 產生校車班次面板和時刻表。

`src/forms.c` 依登入身分產生新增及編輯表單，`src/group-page.c` 處理專案選擇與邀請畫面，`src/food-page.c` 依餐點、預算及步行時間篩選推薦店家。

瀏覽器取得定位、讀取圖磚和繪圖。附近搜尋將定位與圖磚中的候選店家名稱、類別及座標傳給 `src/food-map.c`，與本機清單合併去重，再計算球面距離、依半徑過濾及排序。校車班表沿用 115 學年度資料。

## 師大專屬 AI

開啟 `#ai`，可直接詢問「下一班校車幾點？」或「學生證不見了」。個人課表需要登入。前端使用中文字元雙連詞的餘弦相似度找出最接近的範例，再用站內資料或操作指引回答。支援校車、課表、餐飲、失物和分組報告，無需金鑰，沒有串接生成式模型。問題與對話僅留在當前頁面。原有記帳資料保留在 SQLite，已停用記帳查詢與編輯。
