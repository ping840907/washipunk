# 時律・和紙履帶 (zh-TW Tread Washi)

![display](display.png)

專為 **Pebble Time 2 (`emery`, 200×228, 64 色)** 設計的繁體中文機械和紙錶盤。結合 **Devon Tread 1 交錯履帶機構**、**魔術方塊 3D 翻轉轉場** 與 **鏤空機械＋和紙拼裝美學**，字型採用 **源流明體 (`GenRyuMin2TW`)**。

---

## 特色

- **鏤空機芯＋和紙拼裝結構**：無封閉矩形外框，底層配置暗鐵灰夾板、咬合齒輪、紅寶石軸承與鋼製驅動軸心；各時間元素以獨立和紙零件與打孔紙帶形式鎖附於同一機芯結構上。
- **小時・3D 魔方翻轉機構（左上 3 格）**：
  - 24 小時制支援 `零時`～`貳拾時`、`貳拾壹`～`貳拾參`（12 小時制 `壹時`～`拾貳時`）。
  - 可切換單位「**時／點**」，並支援**個位補零**（`1～9` 時顯示如 `零參點`，`0` 與 `10` 時維持 `零點`、`拾點` 不補零）。
  - 僅對變動的字元執行 3D 翻轉與漸層陰影。
- **星期・直向和紙履帶（右上）**：
  - 與小時區塊上下齊平對齊，固定顯示 `週一`～`週日`，上下滾軸收邊處以淡色露出相鄰星期字元，採單向循環捲動。
- **分鐘・4 條獨立平行斜向履帶（中段）**：
  - `+12°` 傾斜的 4 條獨立打孔紙帶，靠右對齊顯示 `〇分`～`五十九分`，可透過設定切換「**廿／卅**」縮寫及**個位補零**（`1～9` 分顯示如 `〇五分`）。
  - 換分時各履帶僅**單向向前**循環捲動（遇到需要倒回的數字會繞經整個軌道向前滾動較長距離），並依移動格數調整動畫時長。
- **日期・7 格 3D 翻轉機構（底部）**：
  - 支援至 `十二月三十一日`，同樣僅翻轉變動的字元。
- **完整 Clay 自訂設定（16 項設定）**：
  - 7 項獨立調色盤（底艙背景、機械結構、和紙底色、小時字色、分鐘字色、星期日期字色、點綴色），自動計算 64 色反鋸齒與履帶淡色。
  - 小時／分鐘／月份／日期各自獨立切換中文大小寫（預設延續 `zh-TW_Pixel` 習慣：時大、分小、月大、日小）。

---

## 建置方式 (Build)

本專案針對 Pebble SDK 4.x (`emery`) 建置，需先安裝 [Pebble SDK](https://developer.repebble.com/) 及 `pebble-clay`：

```bash
npm install
# 若需重新生成 2-bit 源流明體字型圖集（需先將 GenRyuMin2TW-B.otf / H.otf 置於 tools/fonts/）：
# uv run --with pillow python3 tools/generate_glyphs.py

pebble build
pebble install --emulator emery
```

---

## 致謝 (Acknowledgements)

- [GenRyuMin (源流明體)](https://github.com/ButTaiwan/genryu-font) — SIL Open Font License 1.1
- [Clay](https://github.com/pebble/clay) — MIT License
- [zh-TW_Pixel](https://github.com/ping840907/zh-TW_Pixel) — 設計靈感與中文時間顯示規則基礎
