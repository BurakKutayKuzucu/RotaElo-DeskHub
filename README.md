# RotaElo-DeskHub

ESP-32S + 1.8" ST7735S TFT masaüstü ekranı ve 3D baskı kasası. Lehimsiz (8× Dupont kablo) olarak kurulan bu cihaz; dijital kimlik/QR, [RotaElo](https://github.com/BurakKutayKuzucu/RotaElo) Pomodoro/ELO/görev akışı, yerel ağdan canlı Bambu Lab P2S baskı takibi ve Apple Music / Spotify kapak gösterimi için tasarlandı.

**[Türkçe](#türkçe) · [English](#english)**

![System Architecture](docs/images/architecture_sketch.png)

![Display Pages](docs/images/ui_pages_showcase.png)

---

<a id="türkçe"></a>

## Türkçe

### Ne Yapar?

Ekstra harici buton eklemeden, kasanın arka kapağındaki esnek tuşlarla basılan ESP-32S'in kendi **`BOOT` (`GPIO 0`)** ve **`EN`** tuşlarıyla çalışır:

- **Kısa `BOOT`:** Bekleme ekranından uyandırır veya sayfalar arasında döner (`1 → 5`).
- **Sayfa 3'te 3 sn `BOOT`:** Tek tuşla **1 saatlik (`60:00`)** yerel odak sayacı başlatır / tekrar 3 sn basınca iptal eder.
- **Diğer sayfalarda 3 sn `BOOT`:** Wi-Fi AP ayar panelini (`http://192.168.4.1`) açar.

| Sayfa | İçerik |
| :--- | :--- |
| **1 · Kimlik Kartı** | İsim (`Burak`), bölüm (`EEE`), kısa bilgi ve çevrimiçi durumu. Bilgiler kodda sabit değil, NVS Flash'tan okunur. |
| **2 · Dinamik QR** | Harici kütüphane olmadan ESP-IDF `esp_qrcode_generate()` ile çalışma anında çizilen GitHub / profil QR kodu. |
| **3 · RotaElo & Pomodoro** | USB üzerinden canlı FACEIT Level/ELO, Pomodoro sayacı (kablo kopsa da geri saymaya devam eder; 3 sn `BOOT` ile bağımsız `60:00` başlatılabilir) ve yalnızca o güne özel görevler. |
| **4 · Bambu Lab P2S** | Ev Wi-Fi'ı üzerinden yazıcının yerel **TLS MQTT (`:8883`)** akışına doğrudan bağlanır. Baskı yüzdesi, kalan süre, dosya adı, nozzle ve tabla sıcaklıklarını canlı gösterir. |
| **5 · Apple Music / Spotify** | Windows GSMTC üzerinden canlı `72×72` RGB565 albüm kapağı, baskın renk çerçevesi, kayan başlık ve süre barı. |
| **2 Dk Bekleme Ekranı** | Pomodoro aktif değilse ve müzik çalmıyorsa 2 dk sonra tam ekran animasyona geçer (4 yerleşik prosedürel mod + opsiyonel yerel PROGMEM sprite başlığı). |

---

### Karşılaştığımız Mühendislik Sorunları ve Çözümleri

Projeyi masada gerçek donanımla denerken çıkan problemleri ve uyguladığımız çözümleri not olarak aşağıda topladım:

1. **Yazıcı kapalıyken 5 saniyelik `BOOT` gecikmesi ve donan geçişler**
   - **Sorun:** Bambu P2S kapalıyken veya müzik verisi akarken sayfa geçişleri ağırlaşıyor, `BOOT` tuşu bazen 4–5 saniye sonra tepki veriyordu.
   - **Neden:** ESP32 Arduino Core 3.3.12'de `NetworkClient::_timeout` (30 sn) varsayılanı `Stream::setTimeout(2)` çağrısını gölgeliyor ve `bambuTls.connect()` tek ana döngüyü blokluyordu. Ayrıca varsayılan `256 B` UART RX FIFO'su SPI çizimi sırasında seri veri kaçırıyordu.
   - **Çözüm:** Çift çekirdek ayrımına geçildi — **Core 0** (`bambuNetworkTask`, 8 KB stack, `connect(..., 1500 ms)` zaman aşımı, mutex korumalı sabit `char[]` yapı) sadece Wi-Fi ve TLS MQTT ile ilgileniyor; **Core 1** tamamen TFT çizimine (`fastFillRect()` 256 px blok aktarımı, `~33 ms` sayfa çizimi), `8192 B` UART RX tamponuna ve `esp_timer_get_time()` tabanlı IRAM `GPIO 0` donanım kesmesine (`< 15 ms` tuş tepkisi) ayrıldı.

2. **Bambu Lab P2S'in 10–25 KB'lık MQTT JSON paketleri ve RAM sınırı**
   - **Sorun:** Yazıcıdan gelen dev `report` JSON'larını TLS açıkken `ArduinoJson` ile RAM'e açmak heap parçalanmasına ve çökme riskine yol açıyordu.
   - **Çözüm:** `WiFiClientSecure` soketinden 256 byte'lık parçalarla byte-byte okuyan özel bir MQTT 3.1.1 durum makinesi + sonlu durum JSON anahtar ayıklayıcısı (`BambuStreamParser`) yazıldı. Yalnızca 8 hedef alanı **~100 byte sabit RAM** ile ayıklıyor (çalışırken ~192 KB boş heap kalıyor).

3. **SoftAP ayar panelinde brownout reset ve donan kaydetme**
   - **Sorun:** 3 sn `BOOT` ile AP modu açılınca ESP ara sıra reset atıyor veya telefonda "Kaydet"e basınca sayfa takılıyordu.
   - **Neden:** `19.5 dBm` varsayılan Wi-Fi TX pik akımı (~350–400 mA) USB 5V hattında gerilim düşümü yapıyordu ve arkada Core 0 TLS bağlantısı hâlâ açıktı.
   - **Çözüm:** Hem AP hem STA modunda `WiFi.setTxPower(WIFI_POWER_11dBm)` sınırı kondu, SoftAP açılmadan önce Core 0 ağ görevi temiz duraklatıldı ve HTTP yanıtlarına `Connection: close` eklendi.

4. **Albüm kapağının yüklenmemesi / beyaz nota ikonunda takılı kalması**
   - **Sorun:** Şarkı adı ekrana geliyor ama `72×72` kapak ya boş kalıyor, ya yarım çiziliyor, ya da Apple Music'in kendi gri/beyaz nota yer tutucusu takılı kalıyordu.
   - **Neden:** Apple Music Windows GSMTC, gerçek CDN kapağı inmeden ilk ~0.5–1 sn boyunca geçici bir nota görseli veriyor; bunu şarkı adıyla önbelleğe alınca gerçek kapak hiç gönderilmiyordu. Seri hatta kaçan şeritler de telafi edilmiyordu.
   - **Çözüm:** RotaElo tarafına yer tutucu görsel tespiti + `MediaPropertiesChanged` önbellek temizleme + 10 sn byte-fark kontrolü eklendi. ESP tarafında ise **72-bit satır bitmask'i** ile `art_done` / `art_miss` geri bildirimi kuruldu; tek satır bile kaçsa PC yalnızca eksik şeridi otomatik tekrar yolluyor ve ESP yeniden başlarsa (`boot`) kapağı otomatik tazeliyor.

5. **Üst çubuk metninin kırpılması (`HFFLE MUSIL`), ters kırmızı/mavi ve lekeli GIF**
   - **Sorun:** Ekranın en üst satırı kasa çerçevesinde kesiliyor, kırmızı/mavi kanallar ters görünüyor ve özel GIF'te kahverengimsi nokta artefaktları oluşuyordu.
   - **Çözüm:** Unvision 1.8" panelde `INITR_GREENTAB` fiziksel ofseti (`_colstart=2, _rowstart=1`) korunup `ST77XX_MADCTL_RGB` komutuyla gerçek RGB sırası zorlandı, üst bar `y=9`'a çekildi. GIF başlığı Median-Cut 256 renk paleti + %45 Floyd-Steinberg dithering ile yeniden üretildi.

6. **3D baskı kasa iterasyonları (`v1 → v2.1 → v3`) ve keskin PCB köşeleri**
   - **Sorun:** `v1` elde tutma odaklıydı; `v2` test baskılarında iç kanal Dupont soketlere dar geldi ve ince dikey tırnaklar Z katman çizgilerinden kırıldı. `v3`'te `15°` eğimli masaüstü gövdemizi MakerWorld'deki kanıtlanmış `ESP32_Box_v10` (petek + esnek `BOOT`/`EN` tuşları + açık pin yarıkları) ile doğrudan birleştirdiğimizde, donör kutunun `51.81 mm` iç boyu ve `R1.5` yuvarlak ön köşeleri DOIT ESP32 PCB'sinin (`52.0 × 28.0 mm`) keskin 90° köşelerine ~0.5 mm takıldı.
   - **Çözüm:** Dış ölçülere ve yan kilit raylarına (`0.000 mm`) hiç dokunmadan yalnızca `esp32_pin_kapak_v3.stl` içinde USB tarafına `+0.64 mm` uzatma (`52.45 mm` net boy) ve `R0.45` köşe cebi açıldı — arka kapak ve gövdeyi yeniden basmadan sadece 10 dakikalık pin kapağıyla tam oturdu.

7. **Yerel 1 saatlik Pomodoro ile PC senkron çakışması**
   - **Sorun:** ESP üzerinden 3 sn `BOOT` ile başlatılan sayaç, PC bağlıyken RotaElo'dan gelen bir sonraki `"idle"` paketiyle sıfırlanabiliyor veya 2 dk sonra bekleme GIF'i devreye girebiliyordu.
   - **Çözüm:** `localPomo` sahiplik bayrağı eklendi. Yerel 1 saatlik sayaç çalışırken PC'den gelen `"idle"` paketleri yok sayılır (yalnızca PC'de aktif yeni bir Pomodoro başlatılırsa kontrol PC'ye geçer) ve sayaç bitene kadar bekleme ekranı bastırılır.

---

### Kablolama (Lehimsiz 8× F-F Dupont)

Tüm 8 bağlantı DOIT ESP-32S (30-pin) kartının tek bir pin sırasında yer alır. Detaylı regülatör notları: [`hardware/wiring.md`](hardware/wiring.md).

| 1.8" ST7735S TFT | ESP-32S (30-Pin) | Görev |
| :--- | :--- | :--- |
| `GND` | `GND` | Toprak |
| `VCC` | `3V3` | Güç (`5V / VIN` değil) |
| `SCL` | `D18` (GPIO 18) | VSPI SCK |
| `SDA` | `D23` (GPIO 23) | VSPI MOSI |
| `RES` | `D4` (GPIO 4) | Reset |
| `DC` | `D2` (GPIO 2) | Data / Command |
| `CS` | `D5` (GPIO 5) | Chip Select |
| `BLK` | `D21` (GPIO 21) | Arka ışık (firmware HIGH çeker) |

---

### 3D Baskı Kasa (`hardware/case/`)

Bambu Lab P2S (`0.4 mm` nozzle, PLA, `0.20 mm` katman, 3 duvar, `%15 Gyroid`, **%0 destek**) ile basıldı:

- **`v3` (Güncel — Önerilen):** `15°` eğimli masaüstü gövde + arka kapağa entegre `ESP32_Box_v10` (petek havalandırma, esnek `BOOT`/`EN` tuşları, açık pin yarıkları) + keskin PCB köşe rahatlatmalı pin kapağı.
  - Tek tabla: [`kimlik_kasa_v3_tek_tabla.stl`](hardware/case/kimlik_kasa_v3_tek_tabla.stl) (`govde_v3.stl`, `arka_kapak_v3_fused.stl`, `esp32_pin_kapak_v3.stl`)
  - Kaynak: [`kimlik_kasa_v3.scad`](hardware/case/kimlik_kasa_v3.scad)
  - *Not:* Arka ESP32 yuvası MakerWorld'deki `ESP32_Box_v10` geometrisi temel alınarak uyarlanmıştır.
- **`v2.1` / `v1` (Arşiv):** [`kimlik_kasa_v2.scad`](hardware/case/kimlik_kasa_v2.scad), [`kimlik_kasa.scad`](hardware/case/kimlik_kasa.scad).

---

### Hızlı Kurulum

1. **Kablolama:** Yukarıdaki 8 pini USB takılı değilken bağla.
2. **Arduino IDE:** Kart `ESP32 Dev Module` (`esp32` core 3.x), kütüphaneler yalnızca **`Adafruit GFX Library`** ve **`Adafruit ST7735 and ST7789 Library`**.
3. **Yükleme:** [`firmware/digital_id_card/digital_id_card.ino`](firmware/digital_id_card/digital_id_card.ino) dosyasını yükle (`Connecting...` yazarken kart oto-reset yakalamazsa `BOOT`'a ~2 sn basılı tut).
4. **Wi-Fi Ayarı:** Herhangi bir sayfada (Sayfa 3 hariç) `BOOT`'a 3 sn bas → `DigitalID-Burak` (`12345678`) → `http://192.168.4.1` üzerinden Kimlik, QR, Ev Wi-Fi ve Bambu P2S bilgilerini kaydet.
5. **RotaElo Bağlantısı:** [RotaElo](https://github.com/BurakKutayKuzucu/RotaElo) masaüstü uygulamasında **Ayarlar → Dijital Kimlik (USB)** üzerinden `COM` portunu seç.

---

<a id="english"></a>

## English

### Overview

A solder-free (`8× F-F Dupont`) desktop display built on an **ESP-32S (30-pin)** and a **1.8" ST7735S (`128×160`) TFT** inside a 3D-printed `15°` tilted enclosure. Controlled solely through the board's onboard `BOOT` (`GPIO 0`) and `EN` buttons via compliant flex buttons integrated into the rear lid:

- **Short `BOOT`:** Wake from screensaver or cycle pages (`1 → 5`).
- **3s `BOOT` on Page 3 (Pomodoro):** Start/cancel a standalone **1-hour (`60:00`)** focus timer.
- **3s `BOOT` on any other page:** Open the Wi-Fi SoftAP setup panel (`http://192.168.4.1`, NVS persistent, zero hardcoded credentials).

**Pages:** `1` Digital ID (`Burak · EEE`) · `2` Dynamic QR (`esp_qrcode_generate`) · `3` Live [RotaElo](https://github.com/BurakKutayKuzucu/RotaElo) ELO, Pomodoro & daily special tasks · `4` Direct LAN TLS MQTT (`:8883`) Bambu Lab P2S print status · `5` Live Apple Music / Spotify `72×72` RGB565 cover art · `Idle` 2-min fullscreen screensaver.

### Engineering Problems We Hit & Fixed

1. **5s `BOOT` Lag & UI Freezes When Printer Was Off:** ESP32 Core 3.3.12's `NetworkClient::_timeout` (30s) shadowed `Stream::setTimeout(2)` and stalled `bambuTls.connect()` on the main loop, while the default `256 B` UART RX buffer dropped frames during SPI draws. **Fix:** Pinned Wi-Fi + Bambu TLS MQTT (`1500 ms` connect timeout, mutex-guarded `char[]` snapshot) to **Core 0**; kept **Core 1** dedicated to VSPI (`fastFillRect`, `~33 ms` page render), `8192 B` UART RX buffer, and an `esp_timer_get_time()` IRAM `GPIO 0` ISR (`< 15 ms` response).
2. **10–25 KB Bambu MQTT Payloads vs. ESP32 RAM:** Parsing full printer JSON payloads with `ArduinoJson` alongside mbedTLS risked OOM/fragmentation. **Fix:** Custom MQTT 3.1.1 state machine + byte-by-byte streaming JSON key parser (`BambuStreamParser`) reading 256-byte chunks in **~100 B static RAM** (~192 KB free heap).
3. **SoftAP Brownouts & Stalled Saves:** Default `19.5 dBm` TX spikes (~350–400 mA) sagged the USB 5V rail during SoftAP startup. **Fix:** Capped TX to `WIFI_POWER_11dBm`, paused Core 0 TLS cleanly before AP startup, and enforced `Connection: close`.
4. **Blank / Placeholder-Stuck Album Covers:** Windows GSMTC initially emits Apple Music's monochrome loading note PNG for ~0.5–1s before CDN artwork loads, locking a stale cover in cache; missed UART strips left partial renders. **Fix:** Placeholder heuristic + `MediaPropertiesChanged` invalidation + 10s byte-diff recheck on PC; **72-bit per-row bitmask** (`art_done`/`art_miss`) on ESP32 so RotaElo automatically heals missed strips and re-sends on reboot.
5. **Clipped Top Bar, Swapped Red/Blue & Blotchy GIF:** Preserved `INITR_GREENTAB` hardware offsets (`_colstart=2, _rowstart=1`) while forcing `ST77XX_MADCTL_RGB` and shifting the top bar to `y=9`; re-quantized custom sprite frames with Median-Cut 256-color palette + 45% Floyd-Steinberg dithering.
6. **3D-Printed Case Tolerances (`v1 → v2.1 → v3`):** Early `v2` rails clashed with Dupont headers and thin Z-axis hooks snapped along layer lines. In `v3`, fusing MakerWorld's `ESP32_Box_v10` (honeycomb + flex `BOOT`/`EN` + open pin slots) into our `15°` desktop shell exposed a `~0.5 mm` corner clash between its `51.81 mm` `R1.5` pocket and the sharp 90° corners of the `52.0 × 28.0 mm` DOIT ESP32 PCB. **Fix:** Milled a `+0.64 mm` (`52.45 mm`, `R0.45`) internal USB-end corner relief inside `esp32_pin_kapak_v3.stl` with `0.000 mm` change to outer snap rails.
7. **Standalone 1-Hour Pomodoro vs. PC Sync:** Added a `localPomo` flag so a `60:00` timer started via 3s `BOOT` on Page 3 ignores PC `"idle"` frames (yielding only if an active Pomodoro starts on PC) and suppresses the 2-min idle screensaver.

### Serial JSON Protocol (`115200 8N1`, `\n`-delimited)

```json
{"type":"sync","pomodoro":{"state":"running","remaining_sec":1938,"label":"45/15"},"idle_gif":{"id":"waveform"},"faceit":{"elo":1950,"level":9},"tasks":[{"title":"Lab Raporu 23:59","done":false}],"media":{"playing":true,"title":"Midnight Signal","artist":"Synth Lab","pos_sec":81,"dur_sec":225,"src":"apple","art_id":101,"accent":35933}}
```
Also supports `"type":"art"` (`4×72` RGB565 Base64 strips), `"type":"bambu"`, `"type":"screensaver"`, and `"type":"diag"`.

### License

[MIT License](LICENSE) · Companion Desktop + iOS PWA: [BurakKutayKuzucu/RotaElo](https://github.com/BurakKutayKuzucu/RotaElo)
