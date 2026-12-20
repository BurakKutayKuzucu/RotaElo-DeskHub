# RotaElo-DeskHub

**ESP-32S Embedded Desktop Telemetry & Identity Hub — Multi-Page ST7735S TFT UI, Zero-Heap TLS MQTT (Bambu Lab P2S), Win32 USB UART Bridge (RotaElo Desktop + iPhone PWA), Procedural Screensaver Engine & Parametric OpenSCAD 3D-Printed Enclosure**

![MCU](https://img.shields.io/badge/MCU-ESP--32S%20(30--Pin%20Dual--Core)-E7352C?style=flat-square)
![Display](https://img.shields.io/badge/Display-1.8%22%20ST7735S%20128x160%20VSPI-5865F2?style=flat-square)
![Protocols](https://img.shields.io/badge/Protocols-TLS%20MQTT%203.1.1%20%7C%20UART%20115200%20%7C%20SoftAP%20HTTP-23A55A?style=flat-square)
![CAD](https://img.shields.io/badge/CAD-Parametric%20OpenSCAD%20%7C%200%25%20Supports%20PLA-F59E0B?style=flat-square)
![Ecosystem](https://img.shields.io/badge/Ecosystem-RotaElo%20PC%20%2B%20Supabase%20%2B%20iOS%20PWA-0A84FF?style=flat-square)
![License](https://img.shields.io/badge/License-MIT-71717A?style=flat-square)

**[English](#english) · [Türkçe](#türkçe)**

---

## Live Display UI Showcase (5 Pages + 2-Min Idle Screensaver)

![RotaElo-DeskHub 6-Panel TFT UI Showcase](docs/images/ui_pages_showcase.png)

## Parametric OpenSCAD Enclosure (`v2.1` — 3D Printed on Bambu Lab P2S)

![Parametric OpenSCAD v2.1 CAD Engineering Sheet](docs/images/cad_engineering_sheet.png)

## End-to-End Hardware & Cloud Ecosystem Architecture

```mermaid
flowchart LR
    PWA["iPhone Safari Standalone PWA<br/>(RotaElo web_pwa/ · Vercel · Service Worker)"]
    SB["Supabase Cloud<br/>(PostgreSQL · RLS · Phoenix Realtime WS)"]
    PC["RotaElo Desktop App<br/>(.NET 10 WPF · Zero NuGet · Win32 UART)"]
    ESP["RotaElo-DeskHub (ESP-32S)<br/>(Core 1: ST7735S VSPI + 8 KB UART | Core 0: TLS MQTT)"]
    P2S["Bambu Lab P2S 3D Printer<br/>(Local LAN TLS MQTT :8883)"]
    AP["Phone / Laptop Browser<br/>(Captive Wi-Fi SoftAP · 192.168.4.1)"]

    PWA <-->|"REST + Realtime WS"| SB
    SB <-->|"ClientWebSocket + PostgREST"| PC
    PC -->|"USB Serial 115200 8N1<br/>< 1 KB '\n' JSON (DTR/RTS Off)"| ESP
    P2S <-->|"Direct Local LAN TLS MQTT<br/>(~100 B RAM Stream Parser)"| ESP
    AP <-->|"3s BOOT Hold · HTTP :80<br/>Zero-Hardcode NVS Config"| ESP
```

---

<a id="english"></a>

## English

### Beyond a Simple Digital ID Card

What started as a compact ESP-32S Digital ID Card evolved into a full-stack **Electrical & Electronics Engineering (EEE)** hardware-software project combining **embedded C++ firmware**, **bare-metal networking protocols**, **RF power-integrity debugging**, **parametric mechanical CAD (OpenSCAD)**, **FDM rapid-prototyping tolerance iterations**, and **real-time Desktop + Mobile Cloud synchronization** with [**RotaElo**](https://github.com/BurakKutayKuzucu/RotaElo).

Built with a strict **Phase 1: 100% Zero-Soldering** constraint (`8× F-F Dupont` harness + integrated 3D-printed compliant-mechanism `BOOT` button lever), the device sits permanently on a desk at an ergonomic `12°` angle and functions as an always-on identity badge, live productivity & Pomodoro monitor, and direct local-LAN **Bambu Lab P2S** 3D printer telemetry station.

---

### All 5 Interactive Pages, Live Album Cover Art, Focus Screensaver & Captive Web Panel

Navigation requires **zero external buttons** — everything runs through the ESP-32S's onboard **`BOOT` (`GPIO 0`)** switch actuated by a compliant flex lever printed directly into the rear lid:
* **Short Press:** Wake from screensaver, or cycle pages `1 → 2 → 3 → 4 → 5 → 1`.
* **3-Second Hold:** Pause TLS/MQTT to free heap RAM and launch the **Wi-Fi SoftAP Configuration Web Panel (`http://192.168.4.1`)**.

| Mode | Purpose & Live Capabilities |
| :--- | :--- |
| **Page 1 · Digital ID Card** | Matte Discord Gray (`#1E1F22` / `#2B2D31`) identity screen displaying monogram badge, name (`Burak`), department (`EEE`), specialty (`Embedded & IoT`), handle, and status dot — all editable over Wi-Fi and persisted in NVS Flash. |
| **Page 2 · Dynamic QR Code** | On-chip QR matrix generated dynamically at runtime using ESP-IDF's native `esp_qrcode_generate()` (zero external QR libraries), auto-scaled to fit `128×160` with quiet-zone framing for instant smartphone scanning to GitHub / portfolio. |
| **Page 3 · Live RotaElo Telemetry** | Streams live **FACEIT Level (1–10)** + **ELO**, online/offline pill (`• LIVE` / `• OFF`), active **Pomodoro countdown** (`ODAK` / `MOLA` / `DURDU` / `BOSTA` + progress bar with autonomous offline countdown fallback if USB unplugs), and **today-only special tasks** (up to 3 items, strictly excluding routine daily habits). Uses flicker-free partial region redraws and diff-gated NVS caching. |
| **Page 4 · Bambu Lab P2S Live Print** | Connects directly over local Wi-Fi (STA) to the printer's **TLS MQTT broker (`port 8883`)** using `bblp` + LAN Access Code (works without forcing LAN-Only Mode!). Displays print status (`YAZDIRILIYOR`, `DURAKLATILDI`, `HAZIRLANIYOR`, `TAMAMLANDI`, `BASKIDA DEGIL`), subtask filename, percentage + bar, remaining time (`Xh Ym`), and live **Nozzle** & **Bed** actual/target temperatures. Also accepts fallback USB Serial JSON (`"type":"bambu"`). |
| **Page 5 · Apple Music / Spotify Now Playing** | Live mini-player powered by Windows native WinRT GSMTC (`shcore.dll` zero-NuGet thumbnail stream). Displays the real **`72×72` 16-bit RGB565 album cover** inside a **dynamic dominant-color accent frame**, smooth horizontal marquee scrolling for long track titles, artist name, progress scrubber with live `MM:SS` timestamps, and an animated 4-bar equalizer. Auto-opens when playback starts (unless Pomodoro or an active 3D print is being monitored) and pauses the 2-min screensaver while music plays. |
| **2-Min Fullscreen Idle Screensaver** | **Focus-First Priority Engine:** Whenever Pomodoro is **active** (`running`/`paused` with `remaining_sec > 0`), the screensaver stays suppressed — and starting a Pomodoro from PC or iPhone immediately interrupts the screensaver and switches to Page 3. After **120 seconds** of inactivity with no active Pomodoro (or paused music), the display transitions into a smooth `~5.5 FPS` fullscreen `128×160` screensaver: 4 built-in procedural modes (`EE Waveform`, `Pixel Cat`, `Coffee Steam`, `Minimal Radar`) plus optional drop-in **128×160 indexed RGB565 PROGMEM sprite headers** streamed scanline-by-scanline via `tft.writePixels()` (zero full-frame RAM buffer). |
| **Captive Wi-Fi AP Web Panel** | Zero hardcoded credentials in firmware. Holding `BOOT` for 3 seconds starts SoftAP (`192.168.4.1`) with a responsive dark-mode web UI to update Identity, QR URL, RotaElo defaults, Idle Screensaver mode, Home Wi-Fi STA credentials, and Bambu P2S IP/Serial/Access Code. Password fields stay masked and preserve existing NVS values when left blank. |

![Captive Wi-Fi AP Web Panel Showcase](docs/images/ap_web_panel.png)

---

### Full-Stack RotaElo Ecosystem (Desktop + Supabase Realtime + iPhone PWA → ESP-32S)

This hardware hub is the physical endpoint of the [**RotaElo**](https://github.com/BurakKutayKuzucu/RotaElo) ecosystem:

1. **iPhone Standalone PWA (`web_pwa/` deployed on Vercel):** Mobile-first Safari Add-to-Home-Screen app with offline Service Worker (`sw.js`) and ISO-timestamp drift-free Pomodoro synchronization.
2. **Supabase Cloud Backend:** PostgreSQL tables (`app_state`, `tasks`) with Row Level Security (RLS), `REPLICA IDENTITY FULL`, and **Phoenix Realtime WebSocket** change broadcasting.
3. **RotaElo Windows Desktop App (.NET 10 WPF, Zero NuGet):** Subscribes to Supabase Realtime over raw `ClientWebSocket`, tracks FACEIT ELO, Pomodoro sessions, and daily tasks, encrypts credentials with Windows DPAPI, and runs a zero-dependency **Win32 `kernel32.dll` UART bridge** (`115200 8N1`, `DTR/RTS` disabled to prevent ESP32 auto-reset boot loops, `1–2 Hz` burst cap, `15s` idle heartbeat).
4. **Live Phone-to-Hardware Loop:** Starting a Pomodoro session, checking off a task, or changing the idle screensaver on the **iPhone PWA** syncs via Supabase Realtime to **RotaElo PC** in milliseconds, which immediately transmits a compact `< 1 KB` newline-delimited JSON frame over USB COM to the **ESP-32S** on your desk.

---

### Electrical & Electronics Engineering (EEE) Deep Dive

![8-Wire VSPI Harness & Power Integrity Diagram](docs/images/wiring_pinout_diagram.png)

* **Hardware VSPI Bus, True-RGB MADCTL & Strapping Pin Handling:** Uses ESP-32S hardware VSPI (`SCK = GPIO 18`, `MOSI = GPIO 23`, `CS = GPIO 5`, `RST = GPIO 4`, `DC = GPIO 2`, `BL = GPIO 21`). Preserves Unvision 1.8" Green-Tab hardware matrix offsets (`INITR_GREENTAB`, `_colstart=2, _rowstart=1`, `TFT_ROTATION = 2`) while issuing a direct `ST77XX_MADCTL_RGB` command override for true RGB channel ordering. High-speed `fastFillRect()` (256-px pre-byte-swapped bursts), single-transaction QR rendering, and 1-burst `72×72` cover blits keep full-page switches around **~33 ms**.
* **Dual-Core FreeRTOS Decoupling (`Core 0` Network ↔ `Core 1` UI/USB/ISR):** Offloads all Wi-Fi STA and Bambu Lab P2S TLS MQTT (`WiFiClientSecure::connect(ip, 8883, 1500)` + `BambuStreamParser`) onto a dedicated **Core 0** FreeRTOS task (`bambuNetworkTask`, 8 KB stack, mutex-protected zero-`String` state snapshot, clean AP-mode pause handshake). **Core 1** stays 100% dedicated to VSPI rendering, USB UART parsing, and an `esp_timer_get_time()` IRAM `GPIO 0` hardware interrupt (`< 15 ms` `BOOT` responsiveness even when the 3D printer is powered off).
* **RF Power Integrity & Brownout Elimination:** Initial field tests revealed sporadic ESP-32S brownout resets and stalled HTTP POST responses during SoftAP mode caused by `19.5 dBm` Wi-Fi TX current spikes (~350–400 mA) sagging USB 5V rail voltage. Resolved cleanly by capping RF TX output to `WiFi.setTxPower(WIFI_POWER_11dBm)` in both AP and STA modes, cleanly pausing the Core 0 TLS/MQTT task prior to SoftAP startup, and enforcing `Connection: close` with graceful teardown delay.
* **Zero-Heap-Overflow Bare-Metal TLS MQTT 3.1.1 Client (`~100 B RAM`):** Bambu Lab P2S status payloads (`device/<SERIAL>/report`) routinely span **10–25 KB** of nested JSON. Deserializing full payloads via `ArduinoJson` alongside an active mbedTLS context risks heap fragmentation and OOM crashes on ESP32. Instead, Core 0 runs a custom **MQTT 3.1.1 packet state machine** feeding a **byte-by-byte finite-state JSON key extractor (`BambuStreamParser`)** directly from `WiFiClientSecure` in 256-byte chunks, extracting 8 target telemetry keys in **~100 bytes of fixed static RAM** (~192 KB free heap at runtime).
* **UART FIFO & UTF-8 Reliability:** ESP32's default `HardwareSerial` RX ring buffer is only `256 bytes`, causing silent drops when `115200` baud bursts arrive during SPI screen draws. Calling `Serial.setRxBufferSize(8192)` before `Serial.begin(115200)` eliminates frame loss; a custom 2/3/4-byte UTF-8 → ASCII transcoder maps Turkish glyphs (`ğ, ş, ı, İ, ö, ü, ç`) and typographic ellipsis (`…` `E2 80 A6`) safely for Adafruit GFX's 5×7 font, while pre-cached `char[]` marquee buffers keep scrolling completely heap-free.
* **Self-Healing `72×72` RGB565 Album Art Streaming over 115200 Baud UART (`~10 KB` Static BSS):** On track changes, RotaElo reads the Windows GSMTC `IRandomAccessStreamReference` thumbnail via `shcore.dll!CreateStreamOverRandomAccessStream` (zero NuGet), filters out Apple Music's transient monochrome loading placeholder until real CDN artwork arrives, center-crops & scales to `72×72` RGB565 (`10,368 bytes`), extracts a dominant cover accent color, and streams 18 Base64 JSON strips (`4 rows` = `576 B` raw per frame) into `uint16_t albumArtBuf[72*72]`. A **72-bit per-row completion bitmask** emits `{"ok":true,"rx":"art_done","id":...}` or `{"ok":false,"rx":"art_miss","first":<row>}` so RotaElo's non-blocking Win32 `ClearCommError` reader automatically heals any missed strip and auto-resends covers on ESP-32S reboot (`"rx":"boot"`).
* **Flash Wear Protection:** `Preferences` (NVS) commits occur strictly on value deltas (`saveQuestCache()`), protecting SPI Flash write endurance during continuous `1–2 Hz` USB telemetry streams.

---

### Parametric OpenSCAD CAD & 3D Printing DFM Iterations (`v1` → `v2.1`)

All enclosures are authored parametrically in **OpenSCAD** with separated hardware dimensions and printer clearance variables (`tol_kapak`, `tol_esp_xy`, `tol_tft_xy`, `tol_yay_yarik`) and verified via CLI cross-section renders before slicing on a **Bambu Lab P2S** (`0.4 mm` nozzle, PLA, `0.20 mm` layer height, 3 walls, 15% Gyroid infill, **0% supports**):

* **`v1` ([`kimlik_kasa.scad`](hardware/case/kimlik_kasa.scad)):** Slim handheld snap-fit pocket enclosure with rear cable bay.
* **`v2.1` ([`kimlik_kasa_v2.scad`](hardware/case/kimlik_kasa_v2.scad)):** Dedicated **`12°` tilted desktop stand** featuring cross-mounted vertical `1.8"` TFT (`55.0 × 34.5 mm`) + horizontal `ESP-32S` (`52.0 × 28.0 mm`), right-side parallel USB exit, `15 mm` internal Dupont cable routing cavity, passive top/rear convection slots, and a **single-piece compliant-mechanism cantilever spring** that actuates the ESP-32S's onboard `BOOT` button without any soldering or extra switches.
* **Real FDM Rapid-Prototyping Iterations (`esp32_kizak_test.stl` — 3-Minute Coupon):**
  1. *Iteration 1:* Nominal PCB width + rigid bumps (`28.6 mm` net channel) proved too tight for board tolerances.
  2. *Iteration 2:* Mid-span retention rails collided mechanically with the 30-pin headers and Dupont housings.
  3. *Iteration 3:* Thin `1.0 mm` vertical corner snap hooks sheared along Z-axis FDM layer lines during insertion.
  4. *Final `v2.1` Fix:* Replaced vertical hooks with an unbreakable **slide-in antenna-end pocket** (`4.2 mm` deep, `2.25 mm` slot height) + thick `2.4 mm` USB-end corner stops that clear all 30 pins, widening net channel clearance to `29.9 mm` (`tol_esp_xy = 0.95 mm`). Printed cleanly in one bed via [`kimlik_kasa_v2_tek_tabla.stl`](hardware/case/kimlik_kasa_v2_tek_tabla.stl).

---

### Repository Structure

```text
RotaElo-DeskHub/
├── firmware/
│   ├── 01_ekran_test/
│   │   └── 01_ekran_test.ino               # Step 1: Display RGB/BGR, bezel & BOOT button bring-up test
│   └── digital_id_card/
│       └── digital_id_card.ino             # Main v1.5+ firmware (4 pages, TLS MQTT, UART JSON, Screensaver, SoftAP)
├── hardware/
│   ├── wiring.md                           # Step-by-step 8-wire zero-solder wiring & LDO safety guide
│   └── case/
│       ├── kimlik_kasa.scad                # Parametric OpenSCAD v1 handheld snap-fit enclosure
│       ├── kimlik_kasa_v2.scad             # Parametric OpenSCAD v2.1 12° desktop enclosure (compliant BOOT lever)
│       ├── esp32_kizak_test.stl            # 3-minute ESP-32S cradle & BOOT alignment tolerance coupon
│       ├── govde_v2.stl                    # v2.1 front body STL (print face-down, 0% supports)
│       ├── arka_kapak_v2.stl               # v2.1 rear lid STL (print back-down, 0% supports)
│       └── kimlik_kasa_v2_tek_tabla.stl    # Single-plate combined STL ready for Bambu Studio / OrcaSlicer
├── docs/images/                            # UI showcase, dark CAD sheet, VSPI schematic & AP panel previews
└── LICENSE                                 # MIT License
```

---

### USB Serial JSON Protocol (`115200 8N1`, `\n`-Terminated)

The firmware listens non-blocking on UART0 (`8192 B` RX buffer, `1280 B` line buffer) and supports all 5 wire envelopes (plus live diagnostic telemetry):

```json
{"type":"sync","pomodoro":{"state":"running","remaining_sec":1938,"label":"45/15"},"idle_gif":{"id":"waveform"},"faceit":{"elo":1950,"level":9},"tasks":[{"title":"Lab Raporu 23:59","done":false}],"media":{"playing":true,"title":"Midnight Signal","artist":"Synth Lab","pos_sec":81,"dur_sec":225,"src":"apple","art_id":101,"accent":35933}}
```
```json
{"type":"art","id":101,"y":0,"h":4,"d":"<768-char Base64 of 4x72 RGB565 pixels>"}
```
```json
{"type":"bambu","state":"RUNNING","pct":68,"rem":42,"noz":220,"nozT":220,"bed":60,"bedT":60,"file":"kimlik_kasa_v2"}
```
```json
{"type":"screensaver","on":1}
```
```json
{"type":"diag"}
```
*(Legacy `"type":"questday"` envelopes are also accepted for backward compatibility; `"type":"diag"` returns live free/min heap, last page render time in ms, cover row count, and Wi-Fi/MQTT status.)*

---

### Quick Start & Flashing

1. **Wire Hardware:** Follow [`hardware/wiring.md`](hardware/wiring.md) (8× F-F Dupont wires, check `U1` 3.3V regulator first, zero soldering).
2. **Arduino IDE Setup:**
   * Board: **ESP32 Dev Module** (`esp32` Arduino Core 3.x)
   * Install via Library Manager: **`Adafruit GFX Library`** and **`Adafruit ST7735 and ST7789 Library`**
   * *(All other dependencies — `SPI`, `WiFi`, `WiFiClientSecure`, `WebServer`, `Preferences`, `qrcode.h` — are built into the ESP32 core.)*
3. **Verify Display:** Flash [`firmware/01_ekran_test/01_ekran_test.ino`](firmware/01_ekran_test/01_ekran_test.ino) first to verify panel tab (`INITR_GREENTAB`) and `BOOT` button response.
4. **Flash Main Firmware:** Open [`firmware/digital_id_card/digital_id_card.ino`](firmware/digital_id_card/digital_id_card.ino) and click **Upload** *(hold `BOOT` for ~2s when `Connecting...` appears if your board requires manual boot mode)*.
5. **Configure Over Wi-Fi:** Hold `BOOT` for 3 seconds → connect to `DigitalID-Burak` (`12345678`) → open `http://192.168.4.1` → enter your Identity, QR URL, Home Wi-Fi, and Bambu P2S IP/Serial/Access Code → Save.
6. **Connect to RotaElo (Optional):** In [**RotaElo**](https://github.com/BurakKutayKuzucu/RotaElo) Desktop → **Settings → Digital ID (USB)** → enable stream on your ESP-32S `COM` port.

### License

Licensed under the [MIT License](LICENSE) — `Copyright (c) 2026 RotaElo-DeskHub`.

* **Companion Desktop + iOS PWA Repo:** [BurakKutayKuzucu/RotaElo](https://github.com/BurakKutayKuzucu/RotaElo)
* **GitHub Profile:** [BurakKutayKuzucu](https://github.com/BurakKutayKuzucu)

---

<a id="türkçe"></a>

## Türkçe

### Sadece Bir "Dijital Kimlik Kartı" Değil — Uçtan Uca EEE Donanım & IoT Hub

Başlangıçta basit bir ESP-32S dijital kimlik kartı fikri olarak doğan bu proje; bir **Elektrik-Elektronik Mühendisliği (EEE)** öğrencisi bakış açısıyla **gömülü C++ yazılımı**, **sıfırdan protokol mühendisliği (TLS MQTT 3.1.1 + UART JSON)**, **RF güç bütünlüğü / brownout çözümü**, **parametrik OpenSCAD mekanik tasarımı**, **Bambu Lab P2S üzerinde FDM tolerans iterasyonları** ve [**RotaElo**](https://github.com/BurakKutayKuzucu/RotaElo) masaüstü + mobil PWA ekosistemiyle canlı haberleşen tam kapsamlı bir **Masaüstü Telemetri Merkezi**ne dönüştü.

**Faz 1: %100 Lehimsiz** mühendislik kısıtıyla (8 adet F-F Dupont kablo + arka kapağa entegre 3D baskı esnek `BOOT` yay kolu) tasarlanan cihaz, masada ergonomik `12°` açıyla durarak kimlik kartı, canlı Pomodoro/ELO/görev takip ekranı ve doğrudan yerel ağdan **Bambu Lab P2S** 3D yazıcı izleme monitörü olarak çalışır.

---

### 5 Etkileşimli Sayfa, Canlı Albüm Kapağı, 2 Dk Bekleme Ekranı & Wi-Fi Yönetim Paneli

Ekstra hiçbir buton takılmadan, yalnızca arka kapağa entegre esnek yay koluyla basılan ESP-32S dahili **`BOOT` (`GPIO 0`)** tuşu tüm sistemi yönetir:
* **Kısa Basış:** Bekleme GIF'inden uyanır veya sayfalar arası geçer (`1 → 2 → 3 → 4 → 5 → 1`).
* **3 Saniye Uzun Basış:** RAM rahatlaması için MQTT/STA bağlantısını geçici durdurur ve **Wi-Fi AP Yönetim Panelini (`http://192.168.4.1`)** açar.

| Ekran | Görevi ve Teknik Detayları |
| :--- | :--- |
| **Sayfa 1 · Dijital Kimlik Kartı** | Göz yormayan mat Discord Grisi (`#1E1F22` / `#2B2D31`) temada monogram rozeti, isim (`Burak`), bölüm (`EEE`), uzmanlık (`Embedded & IoT`), handle ve durum göstergesi — tamamı Wi-Fi panelinden güncellenip NVS Flash'a kalıcı kaydedilir. |
| **Sayfa 2 · Dinamik QR Kod** | Harici kütüphane olmadan ESP-IDF dahili `esp_qrcode_generate()` API'si ile NVS'deki URL'den çalışma anında üretilir, `128×160` ekrana tam hizalı ve kolay taranabilir beyaz çerçeve içinde çizilir. |
| **Sayfa 3 · Canlı RotaElo & Pomodoro** | USB UART üzerinden **FACEIT Level (1–10)** + **ELO**, canlı bağlantı rozeti (`• LIVE` / `• OFF`), canlı **Pomodoro geri sayımı** (`ODAK` / `MOLA` / `DURDU` / `BOSTA` + ilerleme barı; USB kopsa bile yerel geri sayım fallback'li) ve **yalnızca o güne özel görevler** (en fazla 3 satır, rutin alışkanlıklar hariç). Titremesiz kısmi alan güncellemesi ve NVS önbellek kullanır. |
| **Sayfa 4 · Bambu Lab P2S Canlı Baskı** | Yerel Wi-Fi (STA) üzerinden yazıcının **TLS MQTT (`port 8883`)** akışına (`bblp` + LAN Access Code, LAN-Only Mode zorunluluğu olmadan) bağlanır. Baskı durumu (`YAZDIRILIYOR`, `DURAKLATILDI`, `HAZIRLANIYOR`, `TAMAMLANDI`, `BASKIDA DEGIL`), dosya adı, büyük yüzde + ilerleme barı, kalan süre (`Xs Ydk`), canlı **Nozzle** ve **Tabla** sıcaklıklarını gösterir. Yedek olarak USB Serial (`"type":"bambu"`) paketlerini de kabul eder. |
| **Sayfa 5 · Apple Music / Spotify Now Playing** | Windows yerel WinRT GSMTC (`shcore.dll` sıfır-NuGet thumbnail akışı) ile gerçek **`72×72` 16-bit RGB565 albüm kapağını** dinamik kapak rengi çerçevesiyle gösterir. Uzun şarkı adları yatay akıcı kayar; altında sanatçı adı, topuzlu ilerleme barı, canlı `MM:SS` süreler ve 4 çubuklu ekolayzer yer alır. Şarkı başlayınca otomatik açılır ve çalarken 2 dk bekleme ekranını erteler. |
| **2 Dk Tam Ekran Bekleme GIF'i** | **Odak Öncelikli Motor:** Pomodoro aktifken (`running`/`paused`, `remaining_sec > 0`) bekleme ekranı açılmaz; bekleme modundayken PC veya iPhone'dan Pomodoro başlatılırsa anında durup Sayfa 3'e geçer. Pomodoro yokken **2 dakika (120 sn)** etkileşim olmayınca `~5.5 FPS` akıcı tam ekran bekleme moduna girer: 4 yerleşik prosedürel animasyon (`EE Dalga`, `Piksel Kedi`, `Kahve Buharı`, `Minimal Radar`) + opsiyonel `128×160` paletli RGB565 PROGMEM sprite başlığı desteği (`tft.writePixels()` satır tamponlu, sıfır tam-kare RAM maliyeti). |
| **Wi-Fi AP Web Paneli (`192.168.4.1`)** | Kodun içinde **hiçbir Wi-Fi şifresi veya yazıcı kodu hardcode edilmez**. 3 sn `BOOT` basışıyla açılan koyu temalı yerel web arayüzünden Kimlik, QR linki, RotaElo önbelleği, Bekleme GIF seçimi, Ev Wi-Fi ve Bambu P2S bilgileri NVS'e kaydedilir; şifre alanları boş bırakılırsa mevcut kayıt korunur. |

---

### RotaElo Masaüstü + Supabase Realtime + iPhone PWA → ESP-32S Ekosistemi

Bu donanım, [**RotaElo**](https://github.com/BurakKutayKuzucu/RotaElo) yazılım ekosisteminin masadaki fiziksel uç noktasıdır:

1. **iPhone Safari Standalone PWA (`web_pwa/` · Vercel):** Ana ekrana eklenebilen, Service Worker destekli ve ISO zaman damgasıyla kaymasız Pomodoro tutan mobil arayüz.
2. **Supabase Bulut Altyapısı:** PostgreSQL (`app_state`, `tasks`), Row Level Security (RLS) ve **Phoenix Realtime WebSocket** üzerinden milisaniyeler içinde durum yayını.
3. **RotaElo Masaüstü (.NET 10 WPF, Sıfır NuGet):** `ClientWebSocket` ile Supabase'i dinler, Windows DPAPI ile şifreleri korur ve sıfır bağımlılıklı **Win32 `kernel32.dll` UART köprüsüyle** (`115200 8N1`, ESP32 reset döngüsünü önlemek için `DTR/RTS` kapalı, `< 1 KB` tek satır JSON) ESP-32S'e anlık paket yollar.
4. **Canlı Mobil → Donanım Akışı:** Telefondaki **iPhone PWA**'dan bir Pomodoro başlattığında veya günün özel görevini eklediğinde değişiklik **Supabase Realtime** üzerinden **PC'deki RotaElo**'ya, oradan da USB UART ile saniyeler içinde **masadaki ESP-32S ekranına** yansır.

---

### Elektrik-Elektronik Mühendisliği (EEE) Teknik Kazanımları

* **Donanımsal VSPI, Gerçek RGB MADCTL & Hızlı Blok Çizim:** `SCK=GPIO 18`, `MOSI=GPIO 23`, `CS=GPIO 5`, `RST=GPIO 4`, `DC=GPIO 2`, `BLK=GPIO 21` pinleriyle yüksek hızlı VSPI; Unvision 1.8" Green-Tab donanım ofseti (`INITR_GREENTAB`, `_colstart=2, _rowstart=1`) korunarak `ST77XX_MADCTL_RGB` ile gerçek RGB renk sırası sağlanır. 256 piksellik `fastFillRect()`, tek SPI transaction QR çizimi ve tek burst `72×72` kapak aktarımı ile tam sayfa geçişleri **~33 ms** sürer.
* **Çift Çekirdekli FreeRTOS Mimarisi (`Core 0` Ağ ↔ `Core 1` Ekran/USB/Kesme):** Wi-Fi STA ve Bambu Lab P2S TLS MQTT (`connect(..., 1500 ms)` + `BambuStreamParser`) bağımsız **Core 0** görevine (`bambuNetworkTask`, 8 KB stack, mutex korumalı, sıfır `String` paylaşımı) ayrıldı. **Core 1** tamamen TFT çizimi, USB seri köprü ve `esp_timer_get_time()` IRAM `GPIO 0` donanım kesmesine odaklandığı için yazıcı kapalıyken bile `BOOT` tepkisi **`< 15 ms`** kalır.
* **RF Güç Bütünlüğü & Brownout Giderimi:** SoftAP modunda ESP-32S'in `19.5 dBm` varsayılan Wi-Fi çıkış gücünde (~350–400 mA pik akım) USB hattında gerilim düşümüne ve reset/donmaya yol açtığı gerçek testte tespit edildi; hem AP hem STA modunda `WiFi.setTxPower(WIFI_POWER_11dBm)` ayarı ve AP öncesi Core 0 TLS/MQTT görevinin temiz duraklatılmasıyla sorun kökten çözüldü.
* **Sıfır Heap Taşmalı Akışkan TLS MQTT 3.1.1 (`~100 Byte RAM`):** Bambu Lab P2S'in 10–25 KB'lık devasa `report` JSON paketlerini RAM'e kopyalamak yerine, Core 0'da 256 byte'lık dilimlerle okuyan özel bir **MQTT 3.1.1 durum makinesi + sonlu durum JSON anahtar ayıklayıcısı (`BambuStreamParser`)** yazıldı — yalnızca 8 hedef alanı **~100 byte sabit RAM** ile ayıklar (çalışma anında ~192 KB boş heap).
* **8 KB UART RX Tamponu & Sıfır-Heap Türkçe UTF-8 Motoru:** ESP32'nin varsayılan 256 byte UART0 RX FIFO'sunun yüksek hızlı akışlarda veri düşürmesini önlemek için `Serial.setRxBufferSize(8192)` yapılandırıldı; Adafruit GFX 5×7 fontunda bozulma olmaması için 2/3/4-byte UTF-8 karakterleri (`ğ, ş, ı, İ, ö, ü, ç` ve `…`) temiz ASCII'ye çevrilir ve şarkı başlığı kaydırması sabit `char[]` tamponuyla sıfır heap harcamasıyla yapılır.
* **ACK Doğrulamalı Canlı `72×72` RGB565 Albüm Kapağı Akışı (`~10 KB` Statik RAM):** Şarkı değiştiğinde RotaElo, Apple Music'in geçici gri nota yer tutucusunu filtreleyip gerçek CDN kapağı geldiği an `shcore.dll` üzerinden `72×72` RGB565'e (`10,368 byte`) çevirir ve 18 Base64 şeridiyle ESP-32S'teki sabit `albumArtBuf` tamponuna akıtır. 72-bit satır bitmask'i eksiksiz alımda `art_done`, tek satır bile kaçarsa `art_miss` döner; RotaElo'nun non-blocking Win32 `ClearCommError` okuyucusu eksik satırı otomatik telafi eder ve ESP yeniden başlarsa (`boot`) kapağı otomatik tekrar yollar.
* **Flash Ömrü Koruması:** NVS (`Preferences`) yazımları yalnızca veri gerçekten değiştiğinde tetiklenir (`saveQuestCache()`).

---

### Parametrik OpenSCAD CAD & 3D Baskı İterasyon Süreci (`v1` → `v2.1`)

Kasa tasarımlarının tamamı **OpenSCAD** ile tamamen parametrik (donanım ölçüleri ve yazıcı toleransları ayrık değişkenlerde) olarak geliştirildi ve **Bambu Lab P2S** (`0.4 mm` nozzle, PLA, `0.20 mm` katman, 3 duvar, `%15 Gyroid`, **%0 destek**) ile üretildi:

* **`v1` ([`kimlik_kasa.scad`](hardware/case/kimlik_kasa.scad)):** İnce, elde taşınabilir geçmeli kasa tasarımı.
* **`v2.1` ([`kimlik_kasa_v2.scad`](hardware/case/kimlik_kasa_v2.scad)):** Masaüstü kullanıma özel **`12°` arkaya eğimli** gövde; dikey `1.8"` TFT (`55.0 × 34.5 mm`) + yatay `ESP-32S` (`52.0 × 28.0 mm`) çapraz yerleşim, sağ yandan paralel USB çıkışı, arkada `15 mm` Dupont kablo odası, pasif soğutma yarıkları ve **ekstra buton/lehim olmadan ESP-32S dahili `BOOT` tuşuna basan tek parça esnek yay kolu**.
* **Gerçek FDM Tolerans & Katman Çizgisi İterasyonları (`esp32_kizak_test.stl` — 3 Dakikalık Test Kuponu):**
  1. *İterasyon 1:* Dar kanal genişliği (`28.6 mm` net) + sert çıkıntılar nedeniyle kart yuvaya oturmadı.
  2. *İterasyon 2:* Orta ray klipsleri 30 pinlik header ve Dupont soketlerle mekanik çakışma yaptı.
  3. *İterasyon 3:* Köşelerdeki ince `1.0 mm` dikey tırnaklar FDM Z-ekseni katman çizgileri boyunca kırıldı.
  4. *Nihai `v2.1` Çözümü:* Kırılmaz **sürgülü anten cebi** (`4.2 mm` derinlik, `2.25 mm` yuva yüksekliği) + 30 pinin tamamından temiz sıyrılan kalın `2.4 mm` USB köşe dayamaları + `+1.0 mm` genişletilmiş kanal (`tol_esp_xy = 0.95 mm`, `29.9 mm` net). Tek tablada [`kimlik_kasa_v2_tek_tabla.stl`](hardware/case/kimlik_kasa_v2_tek_tabla.stl) ile %0 destekli basıldı.

---

### Hızlı Kurulum

1. **Kablolama:** [`hardware/wiring.md`](hardware/wiring.md) tablosuna göre 8 adet F-F Dupont kablo ile bağlantıyı yap (lehimsiz, önce `U1` 3.3V regülatörünü kontrol et).
2. **Arduino IDE Kütüphaneleri:** Kart olarak **ESP32 Dev Module** seç; Library Manager'dan yalnızca **`Adafruit GFX Library`** ve **`Adafruit ST7735 and ST7789 Library`** kur. *(Diğer tüm kütüphaneler ESP32 çekirdeğinde dahili gelir.)*
3. **Ekran Testi:** Önce [`firmware/01_ekran_test/01_ekran_test.ino`](firmware/01_ekran_test/01_ekran_test.ino) ile renkleri ve `BOOT` tuşunu doğrula.
4. **Ana Yazılım:** [`firmware/digital_id_card/digital_id_card.ino`](firmware/digital_id_card/digital_id_card.ino) dosyasını yükle *(gerekirse `Connecting...` yazarken `BOOT` tuşuna ~2 sn basılı tut)*.
5. **Wi-Fi Üzerinden Kurulum:** `BOOT` tuşuna 3 sn basılı tut → `DigitalID-Burak` (`12345678`) ağına bağlan → `http://192.168.4.1` panelinden Kimlik, QR, Ev Wi-Fi ve Bambu P2S ayarlarını kaydet.
6. **RotaElo Bağlantısı (Opsiyonel):** [**RotaElo**](https://github.com/BurakKutayKuzucu/RotaElo) masaüstü uygulamasında **Ayarlar → Dijital Kimlik (USB)** üzerinden `COM` portunu aç.

### Lisans

[MIT Lisansı](LICENSE) altında açık kaynak olarak sunulmuştur — `Copyright (c) 2026 RotaElo-DeskHub`.

* **Masaüstü + iPhone PWA Reposu:** [BurakKutayKuzucu/RotaElo](https://github.com/BurakKutayKuzucu/RotaElo)
* **GitHub Profili:** [BurakKutayKuzucu](https://github.com/BurakKutayKuzucu)
