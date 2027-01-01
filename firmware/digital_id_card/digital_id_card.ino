/*
 * ============================================================================
 * Dijital Kimlik Karti (ESP-32S + 1.8" ST7735S TFT) — Ana Firmware v1.5
 * ============================================================================
 * Donanim : ESP-32S (30 Pin) + Unvision 1.8" TFT LCD (ST7735S, 128x160, BGR, Green Tab)
 * Ortam   : Arduino IDE (Kart: "ESP32 Dev Module")
 *
 * Gerekli Harici Kutuphaneler (Arduino IDE -> Library Manager):
 *   1. Adafruit GFX Library (by Adafruit)
 *   2. Adafruit ST7735 and ST7789 Library (by Adafruit)
 *
 * Dahili ESP32 Kutuphaneleri (ek kurulum gerektirmez):
 *   SPI, WiFi, WiFiClientSecure, WebServer, Preferences, qrcode.h (ESP-IDF)
 *
 * Pin Semasi (KESIN — DEGISMEZ):
 *   CS   = GPIO 5  (D5)     RST  = GPIO 4  (D4)     DC   = GPIO 2  (D2)
 *   MOSI = GPIO 23 (D23)    SCK  = GPIO 18 (D18)    BOOT = GPIO 0
 *   BLK  = 3V3 veya GPIO 21 (D21 otomatik HIGH cekilir)
 *
 * Kontroller (Dahili BOOT Tusu — GPIO 0):
 *   - Kisa bas  : Sayfa degistir (1: Kimlik -> 2: QR -> 3: RotaElo -> 4: Bambu P2S -> 5: Apple Music)
 *   - 3 sn bas  : Sayfa 3 (Pomodoro) acikken 1 saatlik (60:00) yerel odak sayacini baslat/durdur;
 *                 diger sayfalarda Wi-Fi AP Yonetim Panelini ac/kapat
 *                 (SSID: DigitalID-Burak | Sifre: 12345678 | http://192.168.4.1)
 * ============================================================================
 */

#include <math.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <qrcode.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

// Opsiyonel tam ekran 128x160 RGB565 GIF basligi (yerel kullanima ozel; yoksa yerlesik
// prosedurel ekran koruyuculara otomatik gecer ve hatasiz derlenir).
#if defined(__has_include)
  #if __has_include("gengar_gif.h")
    #include "gengar_gif.h"
    #define HAS_CUSTOM_PROGMEM_GIF 1
  #endif
#endif

// ============================================================================
// 1. DONANIM PINLERI VE EKRAN AYARLARI (DEGISMEZ)
// ============================================================================
#define TFT_CS        5
#define TFT_RST       4
#define TFT_DC        2
#define TFT_BL        21   // BLK pini D21'e bagliysa arka isigi acar, 3V3'teyse zararsiz
#define BTN_BOOT      0    // Dahili BOOT tusu (aktif LOW)

// Unvision 1.8" ST7735S: Green Tab fiziksel offset (_colstart=2, _rowstart=1) + setup'ta gercek RGB MADCTL
#define TFT_TAB_TYPE  INITR_GREENTAB
#define TFT_ROTATION  2    // 0 = dikey normal, 2 = dikey 180 derece ters

// Bekleme GIF (Screensaver) ayarlari:
// Pomodoro aktif degilken 2 dk etkilesim olmazsa tam ekran (128x160) secili GIF oynar!
static const unsigned long IDLE_GIF_TIMEOUT_MS = 120000UL; // 2 dakika (120 sn)
static const unsigned long IDLE_GIF_FRAME_MS   = 180;      // Kare suresi (~5.5 FPS akici)

// Wi-Fi AP Yonetim Paneli Ayarlari
static const char* AP_SSID = "DigitalID-Burak";
static const char* AP_PASS = "12345678";

// ============================================================================
// 2. RENK PALETI — Discord Grisi Mat Koyu Tema (RGB565)
// ============================================================================
static const uint16_t COL_BG       = 0x18E4; // #1E1F22 (ana arka plan)
static const uint16_t COL_SURFACE  = 0x2966; // #2B2D31 (kart ic yuzey)
static const uint16_t COL_ELEVATED = 0x3187; // #313338 (yukseltilmis panel)
static const uint16_t COL_BORDER   = 0x4A8B; // #4E5058 (ince kenarlik)
static const uint16_t COL_TEXT     = 0xF79E; // #F2F3F5 (ana metin)
static const uint16_t COL_MUTED    = 0xB5D8; // #B5BAC1 (ikincil metin)
static const uint16_t COL_DIM      = 0x73AE; // #72767D (alt ipucu)
static const uint16_t COL_ACCENT   = 0x5B3E; // #5865F2 (vurgu mavisi)
static const uint16_t COL_ONLINE   = 0x252B; // #23A55A (durum / Bambu yesili)
static const uint16_t COL_WARN     = 0xFD20; // #FFA500 (duraklatma / uyari)
static const uint16_t COL_FACEIT   = 0xFAA0; // #FF5500 (FACEIT turuncusu)
static const uint16_t COL_DANGER   = 0xE208; // #E04040 (hata / sicaklik uyari)
static const uint16_t COL_MUSIC    = 0xF927; // #FA243C (Apple Music vurgu rengi)
static const uint16_t COL_SPOTIFY  = 0x1DC9; // #1DB954 (Spotify yesili)

// Canli 72x72 RGB565 album kapagi statik tamponu (~10 KB BSS, sifir heap parcalanmasi)
static const uint16_t ART_SIZE = 72;
static uint16_t albumArtBuf[ART_SIZE * ART_SIZE];
static int           albumArtId     = 0;
static bool          albumArtReady  = false;
static uint8_t       albumArtRowsRx = 0;
static bool          albumArtDirty  = false;
static unsigned long lastArtStripMs = 0;

// Guvenli unsigned millis() sure kontrolu (asla underflow yapmaz!)
static inline bool elapsedSince(unsigned long now, unsigned long since, unsigned long dur) {
  return (now >= since) && ((now - since) >= dur);
}

// ============================================================================
// 3. VERI YAPILARI VE GLOBAL DURUM
// ============================================================================
static const int TOTAL_PAGES = 5;
static const int MAX_SPECIAL_TASKS = 3;

struct CardConfig {
  // Sayfa 1: Kimlik
  String name;
  String title;
  String org;
  String handle;
  String status;
  // Sayfa 2: QR
  String qrLabel;
  String qrUrl;
  // Sayfa 3: RotaElo NVS Onbellegi
  String faceitNick;
  int    faceitLvl;
  int    faceitElo;
  String idleGifId;           // "cyber_cat" | "waveform" | "coffee" | "radar"
  String tasks[MAX_SPECIAL_TASKS];
  int    taskCount;
  // Sayfa 4: Ev Wi-Fi (STA) & Bambu Lab P2S LAN MQTT (NVS'de saklanir, hardcode YOK)
  String wifiSsid;
  String wifiPass;
  String bambuIp;
  String bambuSerial;
  String bambuCode;
};

struct QuestLiveState {
  bool          online;
  unsigned long lastRxMs;
  String        pomoState;    // "running", "paused", "idle" (+ eski "WORK"/"BREAK")
  bool          isBreakPhase; // true ise MOLA, false ise ODAK
  int           pomoRemSec;   // Kalan saniye
  int           pomoTotalSec; // Ilerleme bari icin toplam sure (saniye)
  String        pomoLabel;    // Orn: "45/15" veya "DeskHub 60dk"
  bool          localPomo;    // true ise BOOT 3 sn ile baslatilan yerel 1 saatlik sayac aktif
  char          localPomoSid[24]; // PC ile idempotent eslestirme icin benzersiz seans ID
  uint16_t      bootNonce;    // Reboot sonrasi SID cakismasini onler
  uint16_t      localPomoSeq; // Her yerel Pomodoro baslatmada artar
  char          pendingDoneSid[24]; // PC bagli degilken biten yerel seans ID'si
  int           pendingDoneMin;     // Biten yerel seans suresi (dk)
  uint8_t       pendingDoneRetries; // PC sync gelince tekrar bildirme sayaci
  unsigned long lastTickMs;
  uint8_t       gifFrame;     // Bekleme GIF aktif kare indeksi
  unsigned long lastGifMs;    // Son GIF kare zamani
  bool          dirtyHeader;
  bool          dirtyPomo;
  bool          dirtyTasks;
};

static void emitLocalPomoEvent(const char* state, int remSec, int totalSec, const char* label, const char* sid) {
  Serial.printf(
    "{\"ok\":true,\"event\":\"local_pomo\",\"state\":\"%s\",\"remaining_sec\":%d,\"total_sec\":%d,\"duration_min\":%d,\"label\":\"%s\",\"sid\":\"%s\"}\n",
    state,
    remSec,
    totalSec,
    (totalSec > 0 ? (totalSec + 30) / 60 : 60),
    (label && label[0] != '\0') ? label : "DeskHub 60dk",
    (sid && sid[0] != '\0') ? sid : "");
}

// Cekirdekler arasi (Core 0 MQTT <-> Core 1 UI) sifir-String guvenli veri yapisi
struct BambuLiveState {
  bool          connected;      // LAN MQTT bagli mi?
  bool          usbMode;        // Son veri USB Serial koprusunden mi geldi?
  bool          hasData;        // En az bir durum paketi alindi mi?
  unsigned long lastRxMs;
  int           percent;        // 0..100
  int           remMin;         // Kalan dakika
  int           nozTemp;        // C
  int           nozTarget;      // C
  int           bedTemp;        // C
  int           bedTarget;      // C
  char          gcodeState[16]; // RUNNING, PAUSE, FINISH, PREPARE, IDLE, FAILED
  char          subtaskName[40];// Kisa baski dosya adi (ASCII)
  bool          dirty;
};

struct NetConfigSnap {
  char     wifiSsid[36];
  char     wifiPass[68];
  char     bambuIp[24];
  char     bambuSerial[28];
  char     bambuCode[20];
  uint32_t gen;
};

struct MediaLiveState {
  bool          playing;
  bool          hasTrack;
  String        source;       // "apple" | "spotify"
  String        title;
  String        artist;
  char          cleanTitle[68];  // Onceden cevrilmis ASCII baslik (sifir heap churn)
  char          cleanArtist[52]; // Onceden cevrilmis ASCII sanatci
  int           cleanTitleLen;
  int           posSec;
  int           durSec;
  int           artId;
  uint16_t      accentColor;  // Dinamik kapak vurgu rengi (0 ise varsayilan)
  unsigned long lastRxMs;
  unsigned long lastTickMs;
  uint8_t       eqFrame;
  unsigned long lastEqMs;
  int           scrollOffset;
  unsigned long lastScrollMs;
  bool          dirtyMeta;    // Ust bar / baslik / sanatci / cerceve (kapagi silmez!)
  bool          dirtyLayout;  // Bos <-> Dolu gecisi (tam govde yenileme)
  bool          dirtyTime;    // Sadece ilerleme bari & sure
};

CardConfig     cfg;
QuestLiveState questState;
BambuLiveState bambuState;
NetConfigSnap  netCfgSnap;
MediaLiveState mediaState;

// FreeRTOS Core 0 Ag/MQTT Gorevi ve Kilit Senkronizasyonu
SemaphoreHandle_t bambuMutex      = nullptr;
TaskHandle_t      bambuTaskHandle = nullptr;
volatile bool     gNetPauseReq    = false;
volatile bool     gNetPaused      = false;
volatile bool     gWifiConnected  = false;
volatile int      gCurrentPage    = 0;

Preferences      prefs;
WebServer        server(80);
WiFiClientSecure bambuTls;
Adafruit_ST7735  tft(TFT_CS, TFT_DC, TFT_RST);

int           currentPage       = 0;
int           pendingPageSwitch = -1; // Serial icinden SPI bloklamadan sayfa gecisi istegi
bool          apMode            = false;
bool          screensaverActive = false;
unsigned long lastActivityMs    = 0;

// Buton durumu (BOOT / GPIO 0 + IRAM donanim kesmesi, <15 ms tepki garantisi)
bool              btnPressed       = false;
bool              longPressHandled = false;
unsigned long     btnDownTime      = 0;
volatile uint8_t  bootIrqCount     = 0;
volatile int64_t  bootIrqLastUs    = 0;
static const unsigned long DEBOUNCE_MS   = 40;
static const unsigned long LONG_PRESS_MS = 2800; // ~3 sn uzun basis

void IRAM_ATTR onBootButtonFall() {
  int64_t nowUs = esp_timer_get_time();
  if ((nowUs - bootIrqLastUs) >= 140000LL) { // 140 ms donanim debounce
    bootIrqLastUs = nowUs;
    uint8_t c = bootIrqCount;
    if (c < 4) bootIrqCount = (uint8_t)(c + 1);
  }
}

// Performans telemetri sayaclari ({"type":"diag"} ile canli olculebilir)
unsigned long lastRenderMs = 0;

// USB Serial satir tamponu (sabit boyut -> 1 KB+ sync ve art seritleri icin guvenli)
static const size_t SERIAL_BUF_SIZE = 1280;
char   serialBuf[SERIAL_BUF_SIZE];
size_t serialBufLen = 0;

// Wi-Fi STA yeniden baglanma zamanlayicisi (Core 0 ag gorevine ozel)
unsigned long lastWifiAttemptMs = 0;
bool          wifiEverStarted   = false;
static const unsigned long WIFI_RETRY_MS    = 15000;
static const unsigned long QUEST_OFFLINE_MS = 60000; // 60 sn paket gelmezse OFFLINE

// ============================================================================
// 4. YARDIMCI FONKSIYONLAR (ASCII Donusumu, Kisa Metin, HTML Escape)
// ============================================================================

// Adafruit GFX 5x7 fontu sadece ASCII destekler.
// Turkce UTF-8 karakterleri bozuk sembol olmadan temiz ASCII'ye cevirir.
String toAscii(const String& input) {
  String out;
  out.reserve(input.length());
  size_t i = 0;
  size_t n = input.length();
  while (i < n) {
    uint8_t c = (uint8_t)input[i];
    if (c < 0x80) {
      if (c >= 32 && c <= 126) out += (char)c;
      i++;
    } else if ((c & 0xE0) == 0xC0 && i + 1 < n) {
      // 2-byte UTF-8 (Turkce harfler)
      uint8_t c2 = (uint8_t)input[i + 1];
      if (c == 0xC3) {
        switch (c2) {
          case 0xA7: out += 'c'; break; // ç
          case 0x87: out += 'C'; break; // Ç
          case 0xB6: out += 'o'; break; // ö
          case 0x96: out += 'O'; break; // Ö
          case 0xBC: out += 'u'; break; // ü
          case 0x9C: out += 'U'; break; // Ü
          default: break;
        }
      } else if (c == 0xC4) {
        switch (c2) {
          case 0x9F: out += 'g'; break; // ğ
          case 0x9E: out += 'G'; break; // Ğ
          case 0xB1: out += 'i'; break; // ı
          case 0xB0: out += 'I'; break; // İ
          default: break;
        }
      } else if (c == 0xC5) {
        switch (c2) {
          case 0x9F: out += 's'; break; // ş
          case 0x9E: out += 'S'; break; // Ş
          default: break;
        }
      }
      i += 2;
    } else if ((c & 0xF0) == 0xE0 && i + 2 < n) {
      // 3-byte UTF-8 (orn. RotaElo kesme isareti '…' E2 80 A6, tire '–'/'—')
      uint8_t c2 = (uint8_t)input[i + 1];
      uint8_t c3 = (uint8_t)input[i + 2];
      if (c == 0xE2 && c2 == 0x80) {
        if (c3 == 0xA6) out += "..";
        else if (c3 == 0x93 || c3 == 0x94) out += '-';
        else if (c3 == 0x98 || c3 == 0x99) out += '\'';
        else if (c3 == 0x9C || c3 == 0x9D) out += '"';
      }
      i += 3;
    } else if ((c & 0xF8) == 0xF0 && i + 3 < n) {
      // 4-byte UTF-8 (emoji vb. guvenle atla)
      i += 4;
    } else {
      i++;
    }
  }
  return out;
}

String truncateText(const String& s, size_t maxChars) {
  if (s.length() <= maxChars) return s;
  if (maxChars <= 2) return s.substring(0, maxChars);
  return s.substring(0, maxChars - 2) + "..";
}

String getInitials(const String& name) {
  String a = toAscii(name);
  a.trim();
  if (a.length() == 0) return "ID";
  String res = "";
  res += (char)toupper(a[0]);
  int sp = a.indexOf(' ');
  if (sp > 0 && sp + 1 < (int)a.length()) {
    res += (char)toupper(a[sp + 1]);
  } else if (a.length() > 1) {
    res += (char)toupper(a[1]);
  }
  return res;
}

void drawCenteredText(const String& text, int y, uint8_t textSize, uint16_t color, int maxChars = 20) {
  String clean = truncateText(toAscii(text), maxChars);
  int charW = 6 * textSize;
  int w = clean.length() * charW;
  int x = (128 - w) / 2;
  if (x < 4) x = 4;
  tft.setTextSize(textSize);
  tft.setTextColor(color);
  tft.setCursor(x, y);
  tft.print(clean);
}

String htmlEscape(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&')       out += "&amp;";
    else if (c == '<')  out += "&lt;";
    else if (c == '>')  out += "&gt;";
    else if (c == '"')  out += "&quot;";
    else if (c == '\'') out += "&#39;";
    else out += c;
  }
  return out;
}

String formatRemainingMin(int totalMin) {
  if (totalMin <= 0) return "0dk";
  int hrs = totalMin / 60;
  int mins = totalMin % 60;
  char buf[16];
  if (hrs > 0) {
    snprintf(buf, sizeof(buf), "%ds %ddk", hrs, mins);
  } else {
    snprintf(buf, sizeof(buf), "%ddk", mins);
  }
  return String(buf);
}

String cleanPrintName(String raw) {
  raw = toAscii(raw);
  raw.trim();
  int slash = raw.lastIndexOf('/');
  if (slash >= 0) raw = raw.substring(slash + 1);
  if (raw.endsWith(".gcode.3mf")) raw = raw.substring(0, raw.length() - 10);
  else if (raw.endsWith(".3mf"))  raw = raw.substring(0, raw.length() - 4);
  else if (raw.endsWith(".gcode")) raw = raw.substring(0, raw.length() - 6);
  if (raw.length() == 0) raw = "Baski Dosyasi";
  return raw;
}

// ============================================================================
// 5. NVS (Preferences) KALICI DEPOLAMA
// ============================================================================
void loadConfig() {
  prefs.begin("digital_id", true);
  cfg.name        = prefs.getString("name",       "Burak");
  cfg.title       = prefs.getString("title",      "EEE");
  cfg.org         = prefs.getString("org",        "Embedded & IoT");
  cfg.handle      = prefs.getString("handle",     "@burak");
  cfg.status      = prefs.getString("status",     "ONLINE");
  cfg.qrLabel     = prefs.getString("qr_label",   "GitHub Profil");
  cfg.qrUrl       = prefs.getString("qr_url",     "https://github.com");
  cfg.faceitNick  = prefs.getString("f_nick",     "Burak");
  cfg.faceitLvl   = prefs.getInt("f_lvl_i",       7);
  cfg.faceitElo   = prefs.getInt("f_elo_i",       1480);
#ifdef HAS_CUSTOM_PROGMEM_GIF
  cfg.idleGifId   = prefs.getString("idle_gif",   "gengar");
#else
  cfg.idleGifId   = prefs.getString("idle_gif",   "waveform");
#endif
  cfg.taskCount   = prefs.getInt("t_cnt",         0);
  if (cfg.taskCount < 0) cfg.taskCount = 0;
  if (cfg.taskCount > MAX_SPECIAL_TASKS) cfg.taskCount = MAX_SPECIAL_TASKS;
  for (int i = 0; i < MAX_SPECIAL_TASKS; i++) {
    String key = "t_" + String(i);
    cfg.tasks[i] = prefs.getString(key.c_str(), "");
  }
  // Ev Wi-Fi ve Bambu P2S (bos varsayilan, asla hardcode yok)
  cfg.wifiSsid    = prefs.getString("w_ssid",     "");
  cfg.wifiPass    = prefs.getString("w_pass",     "");
  cfg.bambuIp     = prefs.getString("b_ip",       "");
  cfg.bambuSerial = prefs.getString("b_sn",       "");
  cfg.bambuCode   = prefs.getString("b_code",     "");
  prefs.end();

  if (cfg.faceitLvl < 1) cfg.faceitLvl = 1;
  if (cfg.faceitLvl > 10) cfg.faceitLvl = 10;
}

void saveConfig() {
  prefs.begin("digital_id", false);
  prefs.putString("name",     cfg.name);
  prefs.putString("title",    cfg.title);
  prefs.putString("org",      cfg.org);
  prefs.putString("handle",   cfg.handle);
  prefs.putString("status",   cfg.status);
  prefs.putString("qr_label", cfg.qrLabel);
  prefs.putString("qr_url",   cfg.qrUrl);
  prefs.putString("f_nick",   cfg.faceitNick);
  prefs.putInt("f_lvl_i",     cfg.faceitLvl);
  prefs.putInt("f_elo_i",     cfg.faceitElo);
  prefs.putString("idle_gif", cfg.idleGifId);
  prefs.putString("w_ssid",   cfg.wifiSsid);
  prefs.putString("w_pass",   cfg.wifiPass);
  prefs.putString("b_ip",     cfg.bambuIp);
  prefs.putString("b_sn",     cfg.bambuSerial);
  prefs.putString("b_code",   cfg.bambuCode);
  prefs.end();
}

// Yalnizca ELO / Level / idle_gif / ozel gorevler degistiginde cagirilir (flash omru korunur)
void saveQuestCache() {
  prefs.begin("digital_id", false);
  prefs.putInt("f_lvl_i",     cfg.faceitLvl);
  prefs.putInt("f_elo_i",     cfg.faceitElo);
  prefs.putString("idle_gif", cfg.idleGifId);
  prefs.putInt("t_cnt",       cfg.taskCount);
  for (int i = 0; i < MAX_SPECIAL_TASKS; i++) {
    String key = "t_" + String(i);
    prefs.putString(key.c_str(), cfg.tasks[i]);
  }
  prefs.end();
}

String normalizeIdleGifId(String id) {
  id.trim();
  id.toLowerCase();
  if (id == "retro_cat") return "cyber_cat";
#ifdef HAS_CUSTOM_PROGMEM_GIF
  if (id == "gengar" || id == "cyber_cat" || id == "waveform" || id == "coffee" || id == "radar") {
    return id;
  }
  return "gengar";
#else
  if (id == "cyber_cat" || id == "waveform" || id == "coffee" || id == "radar") {
    return id;
  }
  return "waveform";
#endif
}

// Oncelik kurali: Pomodoro running veya paused VE remaining_sec > 0 ise AKTIF!
bool isPomodoroActive() {
  String s = questState.pomoState;
  s.toLowerCase();
  bool activeState = (s == "running" || s == "paused" ||
                      s == "work" || s == "break" ||
                      s == "odak" || s == "mola" || s == "durdu");
  return activeState && (questState.pomoRemSec > 0);
}

bool isPomodoroRunning() {
  String s = questState.pomoState;
  s.toLowerCase();
  return (s == "running" || s == "work" || s == "break" || s == "odak" || s == "mola") &&
         (questState.pomoRemSec > 0);
}

// ============================================================================
// 6. HAFIF SIFIR-BAGIMLILIK JSON AYIKLAYICI (USB Serial Koprusu Icin)
// ============================================================================
static const char* findJsonKeyValue(const char* json, const char* key) {
  size_t keyLen = strlen(key);
  const char* p = json;
  bool inStr = false;
  int depth = 0;

  while (*p) {
    if (*p == '\\' && inStr) {
      p += (*(p + 1) ? 2 : 1);
      continue;
    }
    if (*p == '"') {
      if (!inStr) {
        // Olası anahtar baslangici (yalnizca kok nesne derinligi 1'de eslestir)
        if (depth == 1) {
          const char* start = p + 1;
          if (strncmp(start, key, keyLen) == 0 && start[keyLen] == '"') {
            const char* after = start + keyLen + 1;
            while (*after == ' ' || *after == '\t') after++;
            if (*after == ':') {
              after++;
              while (*after == ' ' || *after == '\t') after++;
              return after;
            }
          }
        }
        inStr = true;
      } else {
        inStr = false;
      }
      p++;
      continue;
    }
    if (!inStr) {
      if (*p == '{' || *p == '[') depth++;
      else if (*p == '}' || *p == ']') depth--;
    }
    p++;
  }
  return nullptr;
}

static bool jsonGetString(const char* json, const char* key, String& out, size_t maxLen = 48) {
  const char* v = findJsonKeyValue(json, key);
  if (!v || *v != '"') return false;
  v++;
  out = "";
  out.reserve(maxLen < 32 ? maxLen : 32);
  while (*v && *v != '"') {
    if (*v == '\\' && *(v + 1)) {
      v++;
      if (out.length() < maxLen) {
        if (*v == 'n') out += ' ';
        else out += *v;
      }
    } else if (out.length() < maxLen) {
      out += *v;
    }
    v++;
  }
  return true;
}

static bool jsonGetInt(const char* json, const char* key, int& out) {
  const char* v = findJsonKeyValue(json, key);
  if (!v) return false;
  if (*v == '"') v++; // Sayisal deger tirnak icinde gelirse de kabul et
  if (!((*v >= '0' && *v <= '9') || *v == '-')) return false;
  out = (int)roundf(strtof(v, nullptr));
  return true;
}

static bool jsonGetBool(const char* json, const char* key, bool& out) {
  const char* v = findJsonKeyValue(json, key);
  if (!v) return false;
  if (strncmp(v, "true", 4) == 0 || *v == '1') { out = true; return true; }
  if (strncmp(v, "false", 5) == 0 || *v == '0') { out = false; return true; }
  return false;
}

// Hafif Base64 cozucu (canli 72x72 album kapagi seritleri icin, sifir dinamik bellek)
static int b64Val(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

static size_t decodeBase64ToBytes(const char* src, uint8_t* dst, size_t maxDst) {
  size_t outLen = 0;
  int vals[4];
  int vCnt = 0;
  while (*src && *src != '"' && outLen < maxDst) {
    char c = *src++;
    if (c == '=') break;
    int v = b64Val(c);
    if (v < 0) continue;
    vals[vCnt++] = v;
    if (vCnt == 4) {
      if (outLen < maxDst) dst[outLen++] = (uint8_t)((vals[0] << 2) | (vals[1] >> 4));
      if (outLen < maxDst) dst[outLen++] = (uint8_t)(((vals[1] & 0x0F) << 4) | (vals[2] >> 2));
      if (outLen < maxDst) dst[outLen++] = (uint8_t)(((vals[2] & 0x03) << 6) | vals[3]);
      vCnt = 0;
    }
  }
  if (vCnt >= 2 && outLen < maxDst) {
    dst[outLen++] = (uint8_t)((vals[0] << 2) | (vals[1] >> 4));
    if (vCnt >= 3 && outLen < maxDst) {
      dst[outLen++] = (uint8_t)(((vals[1] & 0x0F) << 4) | (vals[2] >> 2));
    }
  }
  return outLen;
}

static bool jsonGetSubObject(const char* json, const char* key, char* buf, size_t bufSize) {
  const char* v = findJsonKeyValue(json, key);
  if (!v || *v != '{') return false;
  int depth = 0;
  bool inStr = false;
  size_t len = 0;
  const char* p = v;
  while (*p && len + 1 < bufSize) {
    char c = *p;
    buf[len++] = c;
    if (c == '\\' && inStr && *(p + 1) && len + 1 < bufSize) {
      p++;
      buf[len++] = *p;
      p++;
      continue;
    }
    if (c == '"') inStr = !inStr;
    else if (!inStr) {
      if (c == '{') depth++;
      else if (c == '}') {
        depth--;
        if (depth == 0) break;
      }
    }
    p++;
  }
  buf[len] = '\0';
  return (depth == 0 && len > 1);
}

// Hem ["gorev1","gorev2"] hem de [{"title":"gorev1","done":false}] formatini destekler!
static int jsonGetTaskArray(const char* json, const char* key, String* items, int maxItems, size_t maxItemLen = 64) {
  const char* v = findJsonKeyValue(json, key);
  if (!v || *v != '[') return -1; // Anahtar yok
  v++;
  int count = 0;
  while (*v && *v != ']') {
    while (*v == ' ' || *v == '\t' || *v == ',') v++;
    if (*v == ']') break;

    if (*v == '"') {
      // Eski string dizisi formati: "EE201 HW3"
      v++;
      String item;
      while (*v && *v != '"') {
        if (*v == '\\' && *(v + 1)) {
          v++;
          if (item.length() < maxItemLen) item += *v;
        } else if (item.length() < maxItemLen) {
          item += *v;
        }
        v++;
      }
      if (*v == '"') v++;
      item.trim();
      if (item.length() > 0 && count < maxItems) {
        items[count++] = item;
      }
    } else if (*v == '{') {
      // Yeni obje dizisi formati: {"title":"EE201 HW3","done":false}
      char objBuf[192];
      int depth = 0;
      bool inStr = false;
      size_t len = 0;
      while (*v) {
        char c = *v;
        if (len + 1 < sizeof(objBuf)) objBuf[len++] = c;
        if (c == '\\' && inStr && *(v + 1)) {
          v++;
          if (len + 1 < sizeof(objBuf)) objBuf[len++] = *v;
          v++;
          continue;
        }
        if (c == '"') inStr = !inStr;
        else if (!inStr) {
          if (c == '{') depth++;
          else if (c == '}') {
            depth--;
            if (depth == 0) { v++; break; }
          }
        }
        v++;
      }
      objBuf[len] = '\0';
      String title;
      if (jsonGetString(objBuf, "title", title, maxItemLen)) {
        title.trim();
        if (title.length() > 0 && count < maxItems) {
          items[count++] = title;
        }
      }
    } else {
      while (*v && *v != ',' && *v != ']') v++;
    }
  }
  return count;
}

static int computePomoTotalSec(const String& state, const String& label, int remSec) {
  int workMin = 45;
  int breakMin = 15;
  int slash = label.indexOf('/');
  if (slash > 0) {
    int w = label.substring(0, slash).toInt();
    int b = label.substring(slash + 1).toInt();
    if (w > 0 && w <= 180) workMin = w;
    if (b > 0 && b <= 90)  breakMin = b;
  } else if (label.indexOf("60") >= 0) {
    workMin = 60;
  }
  int total = (state == "BREAK" || state == "MOLA") ? (breakMin * 60) : (workMin * 60);
  if (remSec > total) total = remSec;
  if (total <= 0) total = 1;
  return total;
}

// ============================================================================
// 7. BAMBU LAB P2S — SIFIR-HEAP-TASMASI STREAMING TLS MQTT 3.1.1 ISTEMCISI
// ============================================================================
// Bambu Lab 'report' JSON'lari 10-25 KB olabilir. Bu istemci, payload'i RAM'e
// kopyalamadan soketten byte-byte akis (stream) halinde okuyup yalnizca 8
// anahtari ayiklar (~100 byte RAM kullanimi).

class BambuStreamParser {
public:
  void reset() {
    st = ST_SEEK;
    esc = false;
    keyLen = 0;
    valLen = 0;
    valIsStr = false;
    targetField = FLD_NONE;
  }

  void feed(char c) {
    switch (st) {
      case ST_SEEK:
        if (c == '"') {
          st = ST_IN_STRING;
          esc = false;
          keyLen = 0;
        }
        break;

      case ST_IN_STRING:
        if (esc) {
          esc = false;
        } else if (c == '\\') {
          esc = true;
        } else if (c == '"') {
          keyBuf[keyLen] = '\0';
          st = ST_AFTER_STR;
        } else if (keyLen < sizeof(keyBuf) - 1) {
          keyBuf[keyLen++] = c;
        }
        break;

      case ST_AFTER_STR:
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
          break;
        }
        if (c == ':') {
          targetField = matchKey(keyBuf);
          if (targetField != FLD_NONE) {
            st = ST_WAIT_VAL;
            valLen = 0;
          } else {
            st = ST_SEEK;
          }
        } else if (c == '"') {
          st = ST_IN_STRING;
          esc = false;
          keyLen = 0;
        } else {
          st = ST_SEEK;
        }
        break;

      case ST_WAIT_VAL:
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') break;
        if (c == '"') {
          valIsStr = true;
          esc = false;
          valLen = 0;
          st = ST_READ_VAL;
        } else if ((c >= '0' && c <= '9') || c == '-') {
          valIsStr = false;
          valLen = 0;
          valBuf[valLen++] = c;
          st = ST_READ_VAL;
        } else {
          st = ST_SEEK;
        }
        break;

      case ST_READ_VAL:
        if (valIsStr) {
          if (esc) {
            esc = false;
            if (valLen < sizeof(valBuf) - 1) valBuf[valLen++] = c;
          } else if (c == '\\') {
            esc = true;
          } else if (c == '"') {
            valBuf[valLen] = '\0';
            commitField(targetField, valBuf);
            st = ST_SEEK;
          } else if (valLen < sizeof(valBuf) - 1) {
            valBuf[valLen++] = c;
          }
        } else {
          if ((c >= '0' && c <= '9') || c == '.' || c == '-') {
            if (valLen < sizeof(valBuf) - 1) valBuf[valLen++] = c;
          } else {
            valBuf[valLen] = '\0';
            commitField(targetField, valBuf);
            st = ST_SEEK;
            if (c == '"') {
              st = ST_IN_STRING;
              esc = false;
              keyLen = 0;
            }
          }
        }
        break;
    }
  }

private:
  enum State { ST_SEEK, ST_IN_STRING, ST_AFTER_STR, ST_WAIT_VAL, ST_READ_VAL };
  enum Field {
    FLD_NONE = 0,
    FLD_PERCENT,
    FLD_REMAINING,
    FLD_NOZ,
    FLD_NOZ_T,
    FLD_BED,
    FLD_BED_T,
    FLD_STATE,
    FLD_SUBTASK
  };

  State st = ST_SEEK;
  bool  esc = false;
  bool  valIsStr = false;
  Field targetField = FLD_NONE;
  char  keyBuf[32];
  size_t keyLen = 0;
  char  valBuf[48];
  size_t valLen = 0;

  static Field matchKey(const char* k) {
    if (strcmp(k, "mc_percent") == 0)           return FLD_PERCENT;
    if (strcmp(k, "mc_remaining_time") == 0)    return FLD_REMAINING;
    if (strcmp(k, "nozzle_temper") == 0)        return FLD_NOZ;
    if (strcmp(k, "nozzle_target_temper") == 0) return FLD_NOZ_T;
    if (strcmp(k, "bed_temper") == 0)           return FLD_BED;
    if (strcmp(k, "bed_target_temper") == 0)    return FLD_BED_T;
    if (strcmp(k, "gcode_state") == 0)          return FLD_STATE;
    if (strcmp(k, "subtask_name") == 0)         return FLD_SUBTASK;
    return FLD_NONE;
  }

  static void commitField(Field f, const char* v) {
    bool changed = false;
    int iv = (int)roundf(strtof(v, nullptr));
    if (bambuMutex) xSemaphoreTake(bambuMutex, portMAX_DELAY);
    switch (f) {
      case FLD_PERCENT:
        if (iv < 0) iv = 0;
        if (iv > 100) iv = 100;
        if (bambuState.percent != iv) { bambuState.percent = iv; changed = true; }
        break;
      case FLD_REMAINING:
        if (iv < 0) iv = 0;
        if (bambuState.remMin != iv) { bambuState.remMin = iv; changed = true; }
        break;
      case FLD_NOZ:
        if (bambuState.nozTemp != iv) { bambuState.nozTemp = iv; changed = true; }
        break;
      case FLD_NOZ_T:
        if (bambuState.nozTarget != iv) { bambuState.nozTarget = iv; changed = true; }
        break;
      case FLD_BED:
        if (bambuState.bedTemp != iv) { bambuState.bedTemp = iv; changed = true; }
        break;
      case FLD_BED_T:
        if (bambuState.bedTarget != iv) { bambuState.bedTarget = iv; changed = true; }
        break;
      case FLD_STATE: {
        char tmp[16];
        size_t i = 0;
        for (; v[i] && i < sizeof(tmp) - 1; i++) tmp[i] = (char)toupper((unsigned char)v[i]);
        tmp[i] = '\0';
        if (strcmp(bambuState.gcodeState, tmp) != 0) {
          strncpy(bambuState.gcodeState, tmp, sizeof(bambuState.gcodeState) - 1);
          bambuState.gcodeState[sizeof(bambuState.gcodeState) - 1] = '\0';
          changed = true;
        }
        break;
      }
      case FLD_SUBTASK: {
        // Sifir heap tahsisi ile kisa ASCII dosya adi temizleme
        const char* p = strrchr(v, '/');
        p = p ? (p + 1) : v;
        char tmp[40];
        size_t out = 0;
        while (*p && out < sizeof(tmp) - 1) {
          unsigned char c = (unsigned char)*p++;
          if (c >= 32 && c <= 126) tmp[out++] = (char)c;
        }
        tmp[out] = '\0';
        // .gcode.3mf / .3mf / .gcode uzantisini kirp
        if (out > 10 && strcmp(tmp + out - 10, ".gcode.3mf") == 0) tmp[out - 10] = '\0';
        else if (out > 4 && strcmp(tmp + out - 4, ".3mf") == 0)   tmp[out - 4] = '\0';
        else if (out > 6 && strcmp(tmp + out - 6, ".gcode") == 0) tmp[out - 6] = '\0';
        if (tmp[0] == '\0') strcpy(tmp, "Baski Dosyasi");
        if (strcmp(bambuState.subtaskName, tmp) != 0) {
          strncpy(bambuState.subtaskName, tmp, sizeof(bambuState.subtaskName) - 1);
          bambuState.subtaskName[sizeof(bambuState.subtaskName) - 1] = '\0';
          changed = true;
        }
        break;
      }
      default: break;
    }
    bambuState.hasData = true;
    bambuState.usbMode = false;
    bambuState.lastRxMs = millis();
    if (changed) bambuState.dirty = true;
    if (bambuMutex) xSemaphoreGive(bambuMutex);
  }
};

// MQTT 3.1.1 Paket Durum Makinesi (Yalnizca Core 0 Ag Gorevinde calisir)
enum MqttRxState {
  RX_HEADER,
  RX_REMLEN,
  RX_PUB_TOPIC_LEN_HI,
  RX_PUB_TOPIC_LEN_LO,
  RX_PUB_TOPIC_SKIP,
  RX_PUB_PKTID_SKIP,
  RX_PUB_PAYLOAD,
  RX_SKIP_BYTES
};

BambuStreamParser bambuParser;
MqttRxState   mqttRxState     = RX_HEADER;
uint8_t       mqttPktType     = 0;
uint8_t       mqttPktFlags    = 0;
uint32_t      mqttRemLen      = 0;
uint32_t      mqttMult        = 1;
uint16_t      mqttTopicRem    = 0;
uint8_t       mqttPktIdRem    = 0;
unsigned long lastMqttTryMs   = 0;
unsigned long lastMqttPingMs  = 0;
bool          webRoutesInit   = false;
NetConfigSnap core0NetCfg;
uint32_t      core0SeenGen    = 0;

static const unsigned long MQTT_RETRY_ACTIVE_MS = 15000; // Sayfa 4 acikken 15 sn
static const unsigned long MQTT_RETRY_BG_MS     = 60000; // Diger sayfalarda 60 sn
static const unsigned long MQTT_PING_MS         = 25000;

bool hasBambuConfig() {
  return (cfg.bambuIp.length() >= 7 && cfg.bambuSerial.length() >= 4 && cfg.bambuCode.length() >= 4);
}

static bool hasBambuConfigCore0() {
  return (strlen(core0NetCfg.bambuIp) >= 7 &&
          strlen(core0NetCfg.bambuSerial) >= 4 &&
          strlen(core0NetCfg.bambuCode) >= 4);
}

// Core 1 tarafindan cagirilir: guncel Wi-Fi/Bambu ayarlarini Core 0'a guvenle aktarir
void syncNetConfigFromCfg() {
  if (bambuMutex) xSemaphoreTake(bambuMutex, portMAX_DELAY);
  strncpy(netCfgSnap.wifiSsid,    cfg.wifiSsid.c_str(),    sizeof(netCfgSnap.wifiSsid) - 1);
  netCfgSnap.wifiSsid[sizeof(netCfgSnap.wifiSsid) - 1] = '\0';
  strncpy(netCfgSnap.wifiPass,    cfg.wifiPass.c_str(),    sizeof(netCfgSnap.wifiPass) - 1);
  netCfgSnap.wifiPass[sizeof(netCfgSnap.wifiPass) - 1] = '\0';
  strncpy(netCfgSnap.bambuIp,     cfg.bambuIp.c_str(),     sizeof(netCfgSnap.bambuIp) - 1);
  netCfgSnap.bambuIp[sizeof(netCfgSnap.bambuIp) - 1] = '\0';
  strncpy(netCfgSnap.bambuSerial, cfg.bambuSerial.c_str(), sizeof(netCfgSnap.bambuSerial) - 1);
  netCfgSnap.bambuSerial[sizeof(netCfgSnap.bambuSerial) - 1] = '\0';
  strncpy(netCfgSnap.bambuCode,   cfg.bambuCode.c_str(),   sizeof(netCfgSnap.bambuCode) - 1);
  netCfgSnap.bambuCode[sizeof(netCfgSnap.bambuCode) - 1] = '\0';
  netCfgSnap.gen++;
  if (bambuMutex) xSemaphoreGive(bambuMutex);
}

// Core 1 tarafindan cagirilir: Bambu durumunun hizli kilitli kopyasini alir
BambuLiveState getBambuStateSnapshot(bool clearDirty = false) {
  BambuLiveState snap;
  if (bambuMutex) xSemaphoreTake(bambuMutex, portMAX_DELAY);
  snap = bambuState;
  if (clearDirty) bambuState.dirty = false;
  if (bambuMutex) xSemaphoreGive(bambuMutex);
  return snap;
}

static size_t mqttWriteVarLen(uint8_t* dst, uint32_t len) {
  size_t i = 0;
  do {
    uint8_t b = len % 128;
    len /= 128;
    if (len > 0) b |= 0x80;
    dst[i++] = b;
  } while (len > 0 && i < 4);
  return i;
}

static size_t mqttWriteStr(uint8_t* dst, const char* s) {
  uint16_t l = strlen(s);
  dst[0] = (uint8_t)(l >> 8);
  dst[1] = (uint8_t)(l & 0xFF);
  memcpy(dst + 2, s, l);
  return 2 + l;
}

// Yalnizca Core 0 ag gorevinden cagirilir!
void bambuMqttStopCore0() {
  if (bambuTls.connected()) {
    uint8_t disc[2] = {0xE0, 0x00};
    bambuTls.write(disc, 2);
  }
  bambuTls.stop();
  mqttRxState = RX_HEADER;
  bambuParser.reset();

  if (bambuMutex) xSemaphoreTake(bambuMutex, portMAX_DELAY);
  bool wasConn = bambuState.connected;
  bambuState.connected = false;
  if (wasConn) bambuState.dirty = true;
  if (bambuMutex) xSemaphoreGive(bambuMutex);
}

bool bambuMqttSendConnectCore0() {
  char clientId[24];
  snprintf(clientId, sizeof(clientId), "esp32id-%04X", (uint16_t)(ESP.getEfuseMac() & 0xFFFF));
  const char* user = "bblp";
  const char* pass = core0NetCfg.bambuCode;

  uint32_t payloadLen = (2 + strlen(clientId)) + (2 + strlen(user)) + (2 + strlen(pass));
  uint32_t remLen = 10 + payloadLen;

  uint8_t pkt[160];
  if (5 + remLen > sizeof(pkt)) return false;

  size_t idx = 0;
  pkt[idx++] = 0x10; // CONNECT
  idx += mqttWriteVarLen(pkt + idx, remLen);
  pkt[idx++] = 0x00; pkt[idx++] = 0x04;
  pkt[idx++] = 'M';  pkt[idx++] = 'Q'; pkt[idx++] = 'T'; pkt[idx++] = 'T';
  pkt[idx++] = 0x04;
  pkt[idx++] = 0xC2;
  pkt[idx++] = 0x00; pkt[idx++] = 0x3C;

  idx += mqttWriteStr(pkt + idx, clientId);
  idx += mqttWriteStr(pkt + idx, user);
  idx += mqttWriteStr(pkt + idx, pass);

  return (bambuTls.write(pkt, idx) == idx);
}

bool bambuMqttSendSubscribeCore0() {
  char topic[64];
  snprintf(topic, sizeof(topic), "device/%s/report", core0NetCfg.bambuSerial);
  uint32_t remLen = 2 + (2 + strlen(topic)) + 1;
  uint8_t pkt[128];
  if (5 + remLen > sizeof(pkt)) return false;

  size_t idx = 0;
  pkt[idx++] = 0x82; // SUBSCRIBE (QoS 1 zorunlu sabit header)
  idx += mqttWriteVarLen(pkt + idx, remLen);
  pkt[idx++] = 0x00; pkt[idx++] = 0x01; // Packet ID = 1
  idx += mqttWriteStr(pkt + idx, topic);
  pkt[idx++] = 0x00; // Requested QoS 0

  return (bambuTls.write(pkt, idx) == idx);
}

void bambuMqttSendPushAllCore0() {
  char topic[64];
  snprintf(topic, sizeof(topic), "device/%s/request", core0NetCfg.bambuSerial);
  const char* body = "{\"pushing\":{\"sequence_id\":\"0\",\"command\":\"pushall\"}}";
  uint32_t bodyLen = strlen(body);
  uint32_t remLen = (2 + strlen(topic)) + bodyLen;

  uint8_t pkt[192];
  if (5 + remLen > sizeof(pkt)) return;

  size_t idx = 0;
  pkt[idx++] = 0x30; // PUBLISH QoS 0
  idx += mqttWriteVarLen(pkt + idx, remLen);
  idx += mqttWriteStr(pkt + idx, topic);
  memcpy(pkt + idx, body, bodyLen);
  idx += bodyLen;

  bambuTls.write(pkt, idx);
}

void bambuMqttTryConnectCore0() {
  if (gNetPauseReq || WiFi.status() != WL_CONNECTED || !hasBambuConfigCore0()) return;

  bambuMqttStopCore0();
  bambuTls.setInsecure();          // Bambu P2S yerel self-signed TLS sertifikasi
  bambuTls.setHandshakeTimeout(2); // 2 sn TLS el sikisma zaman asimi

  // KRITIK DUZELTME: ESP32 Core 3.x'te connect(ip, port, timeout_ms) acikca ms alir!
  // Eski setTimeout(2) Stream::_timeout'a yazdigi icin 30 sn donmaya yol aciyordu!
  if (!bambuTls.connect(core0NetCfg.bambuIp, 8883, 1500)) {
    if (bambuMutex) xSemaphoreTake(bambuMutex, portMAX_DELAY);
    bambuState.dirty = true;
    if (bambuMutex) xSemaphoreGive(bambuMutex);
    return;
  }

  if (gNetPauseReq || !bambuMqttSendConnectCore0()) {
    bambuMqttStopCore0();
    return;
  }

  // CONNACK bekle (max 1500 ms, AP istegi gelirse aninda iptal)
  unsigned long waitStart = millis();
  while (bambuTls.available() < 4 && !gNetPauseReq && (millis() - waitStart < 1500)) {
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  if (gNetPauseReq || bambuTls.available() < 4) {
    bambuMqttStopCore0();
    return;
  }

  uint8_t ack[4];
  bambuTls.readBytes(ack, 4);
  if (ack[0] != 0x20 || ack[3] != 0x00) {
    bambuMqttStopCore0();
    return;
  }

  if (bambuMutex) xSemaphoreTake(bambuMutex, portMAX_DELAY);
  bambuState.connected = true;
  bambuState.dirty = true;
  if (bambuMutex) xSemaphoreGive(bambuMutex);
  lastMqttPingMs = millis();

  if (bambuMqttSendSubscribeCore0()) {
    bambuMqttSendPushAllCore0();
  }
}

void bambuMqttStepCore0() {
  // Yeni Wi-Fi/Bambu ayari kaydedildiyse mevcut baglantiyi sifirla
  bool cfgUpdated = false;
  if (bambuMutex) xSemaphoreTake(bambuMutex, portMAX_DELAY);
  if (netCfgSnap.gen != core0SeenGen) {
    core0NetCfg = netCfgSnap;
    core0SeenGen = netCfgSnap.gen;
    cfgUpdated = true;
  }
  if (bambuMutex) xSemaphoreGive(bambuMutex);

  if (cfgUpdated) {
    bambuMqttStopCore0();
    WiFi.disconnect(false);
    gWifiConnected = false;
    wifiEverStarted = false;
    lastWifiAttemptMs = 0;
    lastMqttTryMs = 0;
  }

  // Ev Wi-Fi STA yonetimi
  if (core0NetCfg.wifiSsid[0] != '\0') {
    bool wifiOk = (WiFi.status() == WL_CONNECTED);
    if (gWifiConnected != wifiOk) {
      gWifiConnected = wifiOk;
      if (gCurrentPage == 3 && bambuMutex) {
        xSemaphoreTake(bambuMutex, portMAX_DELAY);
        bambuState.dirty = true;
        xSemaphoreGive(bambuMutex);
      }
    }
    if (!wifiOk) {
      if (bambuTls.connected()) bambuMqttStopCore0();
      unsigned long now = millis();
      if (!wifiEverStarted || (now - lastWifiAttemptMs >= WIFI_RETRY_MS)) {
        wifiEverStarted = true;
        lastWifiAttemptMs = now;
        WiFi.disconnect(false);
        WiFi.mode(WIFI_STA);
        WiFi.setTxPower(WIFI_POWER_11dBm); // USB beslemede brownout/reset onleme
        WiFi.setAutoReconnect(true);
        WiFi.begin(core0NetCfg.wifiSsid, core0NetCfg.wifiPass);
      }
      return;
    }
  } else {
    gWifiConnected = false;
    if (bambuTls.connected()) bambuMqttStopCore0();
    return;
  }

  if (!hasBambuConfigCore0()) return;

  bool isConn = false;
  if (bambuMutex) xSemaphoreTake(bambuMutex, portMAX_DELAY);
  isConn = bambuState.connected;
  if (bambuMutex) xSemaphoreGive(bambuMutex);

  if (!isConn || !bambuTls.connected()) {
    if (isConn) bambuMqttStopCore0();
    unsigned long now = millis();
    unsigned long retryInterval = (gCurrentPage == 3) ? MQTT_RETRY_ACTIVE_MS : MQTT_RETRY_BG_MS;
    if (lastMqttTryMs == 0 || (now - lastMqttTryMs >= retryInterval)) {
      lastMqttTryMs = now;
      bambuMqttTryConnectCore0();
    }
    return;
  }

  // Keepalive PINGREQ
  unsigned long now = millis();
  if (now - lastMqttPingMs >= MQTT_PING_MS) {
    lastMqttPingMs = now;
    uint8_t ping[2] = {0xC0, 0x00};
    if (bambuTls.write(ping, 2) != 2) {
      bambuMqttStopCore0();
      return;
    }
  }

  // Gelen MQTT byte'larini Core 0'da hizli blok okuma ile stream-parse et
  uint8_t rxChunk[256];
  int passes = 8;
  while (passes-- > 0 && !gNetPauseReq) {
    int avail = bambuTls.available();
    if (avail <= 0) break;
    int toRead = (avail > (int)sizeof(rxChunk)) ? (int)sizeof(rxChunk) : avail;
    int got = bambuTls.read(rxChunk, toRead);
    if (got <= 0) break;

    for (int i = 0; i < got; i++) {
      uint8_t b = rxChunk[i];
      switch (mqttRxState) {
        case RX_HEADER:
          mqttPktType  = b & 0xF0;
          mqttPktFlags = b & 0x0F;
          mqttRemLen   = 0;
          mqttMult     = 1;
          mqttRxState  = RX_REMLEN;
          break;

        case RX_REMLEN:
          mqttRemLen += (uint32_t)(b & 0x7F) * mqttMult;
          mqttMult *= 128;
          if ((b & 0x80) == 0) {
            if (mqttRemLen == 0) {
              mqttRxState = RX_HEADER;
            } else if (mqttPktType == 0x30) { // PUBLISH
              mqttRxState = RX_PUB_TOPIC_LEN_HI;
            } else {
              mqttRxState = RX_SKIP_BYTES;
            }
          }
          break;

        case RX_PUB_TOPIC_LEN_HI:
          if (mqttRemLen < 2) { mqttRxState = RX_HEADER; break; }
          mqttTopicRem = ((uint16_t)b) << 8;
          mqttRemLen--;
          mqttRxState = RX_PUB_TOPIC_LEN_LO;
          break;

        case RX_PUB_TOPIC_LEN_LO:
          mqttTopicRem |= b;
          mqttRemLen--;
          mqttPktIdRem = ((mqttPktFlags & 0x06) != 0) ? 2 : 0;
          if ((uint32_t)mqttTopicRem + mqttPktIdRem > mqttRemLen) {
            mqttRxState = RX_HEADER;
            break;
          }
          if (mqttTopicRem > 0) {
            mqttRxState = RX_PUB_TOPIC_SKIP;
          } else if (mqttPktIdRem > 0) {
            mqttRxState = RX_PUB_PKTID_SKIP;
          } else if (mqttRemLen > 0) {
            bambuParser.reset();
            mqttRxState = RX_PUB_PAYLOAD;
          } else {
            mqttRxState = RX_HEADER;
          }
          break;

        case RX_PUB_TOPIC_SKIP:
          mqttTopicRem--;
          mqttRemLen--;
          if (mqttTopicRem == 0) {
            if (mqttPktIdRem > 0) {
              mqttRxState = RX_PUB_PKTID_SKIP;
            } else if (mqttRemLen > 0) {
              bambuParser.reset();
              mqttRxState = RX_PUB_PAYLOAD;
            } else {
              mqttRxState = RX_HEADER;
            }
          }
          break;

        case RX_PUB_PKTID_SKIP:
          mqttPktIdRem--;
          mqttRemLen--;
          if (mqttPktIdRem == 0) {
            if (mqttRemLen > 0) {
              bambuParser.reset();
              mqttRxState = RX_PUB_PAYLOAD;
            } else {
              mqttRxState = RX_HEADER;
            }
          }
          break;

        case RX_PUB_PAYLOAD:
          bambuParser.feed((char)b);
          mqttRemLen--;
          if (mqttRemLen == 0) {
            mqttRxState = RX_HEADER;
          }
          break;

        case RX_SKIP_BYTES:
          mqttRemLen--;
          if (mqttRemLen == 0) {
            mqttRxState = RX_HEADER;
          }
          break;
      }
    }
  }
}

// FreeRTOS Core 0 Arka Plan Ag Gorevi: Wi-Fi + TLS/MQTT ASLA Core 1 UI/BOOT'u dondurmaz!
void bambuNetworkTask(void* /*pvParameters*/) {
  for (;;) {
    if (gNetPauseReq) {
      if (!gNetPaused) {
        bambuMqttStopCore0();
        WiFi.disconnect(true);
        gWifiConnected = false;
        gNetPaused = true;
      }
      vTaskDelay(pdMS_TO_TICKS(40));
      continue;
    }
    if (gNetPaused) {
      gNetPaused = false;
      wifiEverStarted = false;
      lastWifiAttemptMs = 0;
      lastMqttTryMs = 0;
    }

    bambuMqttStepCore0();
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}

// ============================================================================
// 8. USB SERIAL JSON KOPRUSU (115200 baud, Non-Blocking)
// ============================================================================
// Per-row 72-bit kapak tamlik bitmask'i (9 byte, her serit yuksekliginde %100 kesin dogrulama)
static uint8_t albumArtRowMask[9] = {0};

static inline void albumArtResetMask() {
  memset(albumArtRowMask, 0, sizeof(albumArtRowMask));
  albumArtRowsRx = 0;
  albumArtReady = false;
}

static uint8_t albumArtCountRows(uint8_t* firstMissingOut = nullptr) {
  uint8_t count = 0;
  bool foundMiss = false;
  uint8_t firstMiss = ART_SIZE;
  for (uint8_t r = 0; r < ART_SIZE; r++) {
    if (albumArtRowMask[r >> 3] & (1u << (r & 7))) {
      count++;
    } else if (!foundMiss) {
      foundMiss = true;
      firstMiss = r;
    }
  }
  if (firstMissingOut) *firstMissingOut = firstMiss;
  return count;
}

static void cacheMediaCleanStrings(const String& rawTitle, const String& rawArtist, const String& src) {
  String ct = toAscii(rawTitle);
  ct.trim();
  if (ct.length() == 0) ct = "Bilinmeyen Parca";
  strncpy(mediaState.cleanTitle, ct.c_str(), sizeof(mediaState.cleanTitle) - 1);
  mediaState.cleanTitle[sizeof(mediaState.cleanTitle) - 1] = '\0';
  mediaState.cleanTitleLen = (int)strlen(mediaState.cleanTitle);

  String ca = toAscii(rawArtist);
  ca.trim();
  if (ca.length() == 0) ca = (src == "spotify") ? "SPOTIFY" : "APPLE MUSIC";
  strncpy(mediaState.cleanArtist, ca.c_str(), sizeof(mediaState.cleanArtist) - 1);
  mediaState.cleanArtist[sizeof(mediaState.cleanArtist) - 1] = '\0';
}

void handleSerialJsonLine(const char* line) {
  String type;
  if (!jsonGetString(line, "type", type, 16)) return;
  type.toLowerCase();

  if (type == "sync" || type == "questday") {
    bool cacheChanged = false;
    bool wasOnline = questState.online;
    questState.online = true;
    questState.lastRxMs = millis();
    if (!wasOnline) questState.dirtyHeader = true;

    // 0) FACEIT verisi: yeni "faceit":{"elo":2100,"level":10} VEYA eski kok "elo"/"lvl"
    int elo = -1, lvl = -1;
    char faceitBuf[96];
    if (jsonGetSubObject(line, "faceit", faceitBuf, sizeof(faceitBuf))) {
      jsonGetInt(faceitBuf, "elo", elo);
      if (!jsonGetInt(faceitBuf, "level", lvl)) jsonGetInt(faceitBuf, "lvl", lvl);
    } else {
      jsonGetInt(line, "elo", elo);
      if (!jsonGetInt(line, "lvl", lvl)) jsonGetInt(line, "level", lvl);
    }
    if (elo >= 0 && elo <= 99999 && cfg.faceitElo != elo) {
      cfg.faceitElo = elo;
      cacheChanged = true;
      questState.dirtyHeader = true;
    }
    if (lvl >= 1) {
      if (lvl > 10) lvl = 10;
      if (cfg.faceitLvl != lvl) {
        cfg.faceitLvl = lvl;
        cacheChanged = true;
        questState.dirtyHeader = true;
      }
    }

    // 1) Eski 'pomo' + 2) Yeni 'pomodoro' nesnelerini once gecici degiskenlerde ayikla
    //    (Yerel 1 saatlik sayac aktifken PC'den gelen 'idle' paketleri sayaci ezmesin!)
    char pomoBuf[180];
    bool hadLegacyPomo = jsonGetSubObject(line, "pomo", pomoBuf, sizeof(pomoBuf));
    bool hasNewPomo    = false;
    String inPomoState = questState.pomoState;
    bool   inBreak     = questState.isBreakPhase;
    String inPomoLabel = questState.pomoLabel;
    int    inPomoRem   = questState.pomoRemSec;

    if (hadLegacyPomo) {
      String st, lbl;
      int rem = inPomoRem;
      if (jsonGetString(pomoBuf, "state", st, 12)) {
        st.toUpperCase();
        inBreak = (st == "BREAK" || st == "MOLA");
        inPomoState = "idle";
        if (st == "WORK" || st == "BREAK" || st == "ODAK" || st == "MOLA" || st == "RUNNING") inPomoState = "running";
        else if (st == "PAUSED" || st == "DURDU") inPomoState = "paused";
      }
      if (jsonGetString(pomoBuf, "label", lbl, 16)) {
        inPomoLabel = lbl;
      }
      if (jsonGetInt(pomoBuf, "rem", rem)) {
        if (rem < 0) rem = 0;
        inPomoRem = rem;
      }
    }

    // 2) Yeni 'pomodoro' nesnesi (oncelikli): {"state":"running"|"paused"|"idle","remaining_sec":2540,"label":"45/15"}
    if (jsonGetSubObject(line, "pomodoro", pomoBuf, sizeof(pomoBuf))) {
      hasNewPomo = true;
      String st, lbl;
      int rem = inPomoRem;
      if (jsonGetString(pomoBuf, "state", st, 16)) {
        st.toLowerCase();
        if (st == "work" || st == "odak") { st = "running"; inBreak = false; }
        else if (st == "break" || st == "mola") { st = "running"; inBreak = true; }
        else if (st == "durdu") { st = "paused"; }
        else if (st != "running" && st != "paused") { st = "idle"; }
        inPomoState = st;
      }
      if (jsonGetString(pomoBuf, "label", lbl, 16)) {
        inPomoLabel = lbl;
      }
      if (jsonGetInt(pomoBuf, "remaining_sec", rem) || jsonGetInt(pomoBuf, "rem", rem)) {
        if (rem < 0) rem = 0;
        inPomoRem = rem;
      }
    }

    if (hadLegacyPomo || hasNewPomo) {
      bool pcPomoActive = ((inPomoState == "running" || inPomoState == "paused") && inPomoRem > 0);
      // Yerel 1 saatlik sayac calisiyorsa: PC bosta ('idle') iken sayaci ezme ve
      // PC'ye canli kalan sureyi bildir ki RotaElo hemen yakalasin;
      // PC gercekten sayaci devralip 'running' gondermeye baslayinca kontrolu PC'ye birak.
      if (questState.localPomo && !pcPomoActive) {
        emitLocalPomoEvent("running", questState.pomoRemSec, questState.pomoTotalSec,
                           questState.pomoLabel.c_str(), questState.localPomoSid);
      } else {
        if (pcPomoActive && questState.localPomo) {
          questState.localPomo = false;
        }
        bool pomoChanged = false;
        if (questState.isBreakPhase != inBreak) { questState.isBreakPhase = inBreak; pomoChanged = true; }
        if (questState.pomoState != inPomoState) { questState.pomoState = inPomoState; pomoChanged = true; }
        if (questState.pomoLabel != inPomoLabel) { questState.pomoLabel = inPomoLabel; pomoChanged = true; }
        if (questState.pomoRemSec != inPomoRem) { questState.pomoRemSec = inPomoRem; pomoChanged = true; }
        int tot = computePomoTotalSec(questState.isBreakPhase ? "BREAK" : "WORK",
                                      questState.pomoLabel, questState.pomoRemSec);
        if (questState.pomoTotalSec != tot) { questState.pomoTotalSec = tot; pomoChanged = true; }
        questState.lastTickMs = millis();
        if (pomoChanged) questState.dirtyPomo = true;
      }

      // PC yokken tamamlanmis bir DeskHub Pomodoro varsa sync paketinde PC'ye tekrar bildir (PC idempotent isler)
      if (questState.pendingDoneRetries > 0 && questState.pendingDoneSid[0] != '\0') {
        emitLocalPomoEvent("completed", 0, questState.pendingDoneMin * 60, "DeskHub 60dk", questState.pendingDoneSid);
        questState.pendingDoneRetries--;
      }
    }

    // 3) Yeni 'idle_gif' nesnesi: {"id":"cyber_cat"} (veya duz string "cyber_cat")
    char gifBuf[96];
    String newGifId;
    bool hasGifField = false;
    if (jsonGetSubObject(line, "idle_gif", gifBuf, sizeof(gifBuf))) {
      hasGifField = jsonGetString(gifBuf, "id", newGifId, 24);
    } else if (jsonGetString(line, "idle_gif", newGifId, 24)) {
      hasGifField = true;
    }
    if (hasGifField) {
      newGifId = normalizeIdleGifId(newGifId);
      if (cfg.idleGifId != newGifId) {
        cfg.idleGifId = newGifId;
        cacheChanged = true;
        questState.gifFrame = 0;
      }
    }

    // 4) Ozel gorevler dizisi: hem ["..."] hem [{"title":"...","done":false}] destekler
    String newTasks[MAX_SPECIAL_TASKS];
    int newCount = jsonGetTaskArray(line, "tasks", newTasks, MAX_SPECIAL_TASKS, 64);
    if (newCount >= 0) {
      bool tasksChanged = (newCount != cfg.taskCount);
      for (int i = 0; i < MAX_SPECIAL_TASKS; i++) {
        String val = (i < newCount) ? newTasks[i] : "";
        if (cfg.tasks[i] != val) {
          cfg.tasks[i] = val;
          tasksChanged = true;
        }
      }
      if (tasksChanged) {
        cfg.taskCount = newCount;
        cacheChanged = true;
        questState.dirtyTasks = true;
      }
    }

    // 5) Canli Apple Music / Spotify (GSMTC yerel USB akisi):
    //    {"playing":true,"title":"...","artist":"...","pos_sec":42,"dur_sec":210,"src":"apple","art_id":101,"accent":35933}
    char mediaBuf[320];
    if (jsonGetSubObject(line, "media", mediaBuf, sizeof(mediaBuf))) {
      bool mPlay = false;
      String mTitle = "", mArtist = "", mSrc = "apple";
      int mPos = 0, mDur = 0, mArtId = 0, mAccent = 0;
      bool hadPlay = jsonGetBool(mediaBuf, "playing", mPlay);
      jsonGetString(mediaBuf, "title", mTitle, 64);
      jsonGetString(mediaBuf, "artist", mArtist, 48);
      jsonGetString(mediaBuf, "src", mSrc, 12);
      jsonGetInt(mediaBuf, "pos_sec", mPos);
      jsonGetInt(mediaBuf, "dur_sec", mDur);
      jsonGetInt(mediaBuf, "art_id", mArtId);
      jsonGetInt(mediaBuf, "accent", mAccent);
      if (mPos < 0) mPos = 0;
      if (mDur < 0) mDur = 0;
      if (mArtId < 0) mArtId = 0;
      mTitle.trim();
      mArtist.trim();
      mSrc.toLowerCase();
      if (mSrc != "spotify") mSrc = "apple";
      bool mHas = (mTitle.length() > 0 || mArtist.length() > 0);
      bool prevPlaying = mediaState.playing;
      uint16_t accCol = (mAccent > 0 && mAccent <= 0xFFFF) ? (uint16_t)mAccent : 0;

      if (mediaState.hasTrack != mHas) {
        mediaState.hasTrack = mHas;
        mediaState.dirtyLayout = true;
      }
      if (hadPlay && mediaState.playing != mPlay) {
        mediaState.playing = mPlay;
        mediaState.dirtyMeta = true;
        mediaState.dirtyTime = true;
      }
      if (mediaState.source != mSrc) {
        mediaState.source = mSrc;
        mediaState.dirtyMeta = true;
      }
      if (mediaState.accentColor != accCol) {
        mediaState.accentColor = accCol;
        mediaState.dirtyMeta = true;
        mediaState.dirtyTime = true;
      }
      bool textChanged = false;
      if (mediaState.title != mTitle) {
        mediaState.title = mTitle;
        mediaState.scrollOffset = 0;
        mediaState.dirtyMeta = true;
        textChanged = true;
      }
      if (mediaState.artist != mArtist) {
        mediaState.artist = mArtist;
        mediaState.dirtyMeta = true;
        textChanged = true;
      }
      if (textChanged || mediaState.cleanTitle[0] == '\0') {
        cacheMediaCleanStrings(mediaState.title, mediaState.artist, mediaState.source);
      }
      if (mediaState.artId != mArtId) {
        mediaState.artId = mArtId;
        if (mArtId != albumArtId) {
          albumArtResetMask();
          albumArtDirty = true; // Yeni parca -> yer tutucu ciz (sonra seritler canli boyanir)
        } else if (albumArtReady || albumArtRowsRx > 0) {
          albumArtDirty = true;
        }
      }
      if (mediaState.posSec != mPos || mediaState.durSec != mDur) {
        mediaState.posSec = mPos;
        mediaState.durSec = mDur;
        mediaState.dirtyTime = true;
      }
      mediaState.lastRxMs = millis();
      mediaState.lastTickMs = millis();

      // Sarki yeni basladiginda (durdu -> caliyor) ve Pomodoro/aktif 3D baski izlenmiyorsa
      // SPI'yi serial dongusu icinde bloklamadan Sayfa 5'e gecis istegi birak!
      BambuLiveState bSnap = getBambuStateSnapshot(false);
      bool watchingActivePrint = (currentPage == 3 && strcmp(bSnap.gcodeState, "RUNNING") == 0);
      if (!prevPlaying && mediaState.playing && mediaState.hasTrack && !isPomodoroActive() && !watchingActivePrint && !apMode) {
        lastActivityMs = millis();
        if (screensaverActive || currentPage != 4) {
          pendingPageSwitch = 4;
        }
      }
    }

    if (cacheChanged) saveQuestCache();
    Serial.println("{\"ok\":true,\"rx\":\"rotaelo\"}");

  } else if (type == "art") {
    // Canli 72x72 RGB565 album kapagi seridi: {"type":"art","id":101,"y":0,"h":4,"d":"..."}
    int id = 0, y = 0, h = 0;
    if (jsonGetInt(line, "id", id) && jsonGetInt(line, "y", y) && jsonGetInt(line, "h", h)) {
      const char* dPtr = findJsonKeyValue(line, "d");
      if (id > 0 && dPtr && *dPtr == '"' && y >= 0 && h > 0 && (y + h) <= ART_SIZE) {
        if (albumArtId != id) {
          albumArtId = id;
          albumArtResetMask();
          memset(albumArtBuf, 0, sizeof(albumArtBuf));
        }
        uint8_t* dst = (uint8_t*)&albumArtBuf[y * ART_SIZE];
        size_t expected = (size_t)h * ART_SIZE * 2;
        size_t decoded = decodeBase64ToBytes(dPtr + 1, dst, expected);
        if (decoded >= expected) {
          lastArtStripMs = millis();
          for (int r = y; r < y + h; r++) {
            albumArtRowMask[r >> 3] |= (uint8_t)(1u << (r & 7));
          }
          uint8_t firstMiss = ART_SIZE;
          albumArtRowsRx = albumArtCountRows(&firstMiss);

          // Tek SPI burst'u ile seridi dogrudan ekrana bas (Sayfa 5 aciksa)
          if (!apMode && !screensaverActive && pendingPageSwitch < 0 && currentPage == 4 && mediaState.hasTrack) {
            tft.startWrite();
            tft.setAddrWindow(28, 25 + y, ART_SIZE, h);
            tft.writePixels(&albumArtBuf[y * ART_SIZE], (uint32_t)h * ART_SIZE);
            tft.endWrite();
          } else {
            albumArtDirty = true;
          }

          if (albumArtRowsRx >= ART_SIZE) {
            bool newlyDone = !albumArtReady;
            albumArtReady = true;
            if (newlyDone || (y + h >= ART_SIZE)) {
              Serial.printf("{\"ok\":true,\"rx\":\"art_done\",\"id\":%d}\n", id);
            }
          } else if (y + h >= ART_SIZE) {
            // Son serit geldi ama arada eksik satir var -> PC'ye eksigi bildir (otomatik telafi!)
            Serial.printf("{\"ok\":false,\"rx\":\"art_miss\",\"id\":%d,\"rows\":%u,\"first\":%u}\n",
                          id, (unsigned)albumArtRowsRx, (unsigned)firstMiss);
          }
        }
      }
    }

  } else if (type == "bambu") {
    // Yedek USB Serial Bambu koprusu (Core 0/1 mutex korumali)
    String st, fn;
    int v = 0;
    if (bambuMutex) xSemaphoreTake(bambuMutex, portMAX_DELAY);
    if (jsonGetString(line, "state", st, 15)) {
      st.toUpperCase();
      strncpy(bambuState.gcodeState, st.c_str(), sizeof(bambuState.gcodeState) - 1);
      bambuState.gcodeState[sizeof(bambuState.gcodeState) - 1] = '\0';
    }
    if (jsonGetInt(line, "pct", v))  bambuState.percent   = constrain(v, 0, 100);
    if (jsonGetInt(line, "rem", v))  bambuState.remMin    = max(0, v);
    if (jsonGetInt(line, "noz", v))  bambuState.nozTemp   = v;
    if (jsonGetInt(line, "nozT", v)) bambuState.nozTarget = v;
    if (jsonGetInt(line, "bed", v))  bambuState.bedTemp   = v;
    if (jsonGetInt(line, "bedT", v)) bambuState.bedTarget = v;
    if (jsonGetString(line, "file", fn, 39)) {
      String clean = cleanPrintName(fn);
      strncpy(bambuState.subtaskName, clean.c_str(), sizeof(bambuState.subtaskName) - 1);
      bambuState.subtaskName[sizeof(bambuState.subtaskName) - 1] = '\0';
    }
    bambuState.hasData = true;
    bambuState.usbMode = true;
    bambuState.lastRxMs = millis();
    bambuState.dirty = true;
    if (bambuMutex) xSemaphoreGive(bambuMutex);
    Serial.println("{\"ok\":true,\"rx\":\"bambu\"}");

  } else if (type == "wifi") {
    // Hizli USB uzerinden Wi-Fi SSID / Sifre duzeltme (Core 0 otomatik yeniden baglanir)
    String s, p;
    bool ch = false;
    if (jsonGetString(line, "ssid", s, 32)) { s.trim(); cfg.wifiSsid = s; ch = true; }
    if (jsonGetString(line, "pass", p, 64)) { cfg.wifiPass = p; ch = true; }
    if (ch) {
      saveConfig();
      syncNetConfigFromCfg();
      Serial.println("{\"ok\":true,\"rx\":\"wifi\"}");
    }
  } else if (type == "screensaver") {
    // Hizli test komutu: {"type":"screensaver","on":1} ile 2 dk beklemeden GIF'i gor
    int on = 1;
    jsonGetInt(line, "on", on);
    if (on && !isPomodoroActive() && !apMode) {
      screensaverActive = true;
      questState.gifFrame = 0;
      questState.lastGifMs = 0;
    } else {
      screensaverActive = false;
      lastActivityMs = millis();
      renderCurrentPage();
    }
    Serial.println("{\"ok\":true,\"rx\":\"screensaver\"}");
  } else if (type == "diag") {
    // Canli performans & bellek teshis paketi
    BambuLiveState bSnap = getBambuStateSnapshot(false);
    Serial.printf("{\"ok\":true,\"rx\":\"diag\",\"heap\":%u,\"min_heap\":%u,\"page\":%d,\"render_ms\":%lu,\"art_id\":%d,\"art_rows\":%u,\"art_ready\":%s,\"wifi\":%s,\"bambu\":%s}\n",
                  (unsigned)ESP.getFreeHeap(),
                  (unsigned)ESP.getMinFreeHeap(),
                  currentPage,
                  lastRenderMs,
                  albumArtId,
                  (unsigned)albumArtRowsRx,
                  albumArtReady ? "true" : "false",
                  gWifiConnected ? "true" : "false",
                  bSnap.connected ? "true" : "false");
  }
}

void serialBridgeLoop() {
  int linesHandled = 0;
  // Tek turda max 8 satir isle, fakat BOOT tusuna basildiysa aninda kes ve UI'a don!
  while (Serial.available() > 0 && linesHandled < 8 && bootIrqCount == 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      if (serialBufLen > 0) {
        serialBuf[serialBufLen] = '\0';
        handleSerialJsonLine(serialBuf);
        serialBufLen = 0;
        linesHandled++;
      }
    } else if (serialBufLen < SERIAL_BUF_SIZE - 1) {
      serialBuf[serialBufLen++] = c;
    } else {
      // Satir tasmasi -> sifirla
      serialBufLen = 0;
    }
  }
}

// ============================================================================
// 9. EKRAN CIZIM FONKSIYONLARI (Yuksek Hizli SPI + Titremesiz Kismi Guncelleme)
// ============================================================================
// 256-piksellik onceden byte-swapped statik bloklarla Adafruit'in 32px fillRect'inden ~4x daha hizli!
void fastFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  if (w <= 0 || h <= 0) return;
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > 128) w = 128 - x;
  if (y + h > 160) h = 160 - y;
  if (w <= 0 || h <= 0) return;

  static uint16_t fillBuf[256];
  uint16_t swapped = (uint16_t)((color << 8) | (color >> 8));
  uint32_t total = (uint32_t)w * (uint32_t)h;
  uint32_t chunk = (total < 256) ? total : 256;
  for (uint32_t i = 0; i < chunk; i++) fillBuf[i] = swapped;

  tft.startWrite();
  tft.setAddrWindow(x, y, w, h);
  while (total > 0) {
    uint32_t n = (total < 256) ? total : 256;
    tft.writePixels(fillBuf, n, true, true);
    total -= n;
  }
  tft.endWrite();
}

static inline void fastFillScreen(uint16_t color) {
  fastFillRect(0, 0, 128, 160, color);
}

void drawTopBar(const char* leftLabel, int pageIndex, uint16_t dotColor) {
  fastFillRect(0, 0, 128, 21, COL_SURFACE);
  tft.drawFastHLine(0, 21, 128, COL_BORDER);

  // Kasa ust cercevesinden tam kurtarmak icin y=9..16 hizalamasi
  tft.fillCircle(9, 12, 3, dotColor);

  tft.setTextSize(1);
  tft.setTextColor(COL_MUTED);
  tft.setCursor(17, 9);
  tft.print(truncateText(toAscii(String(leftLabel)), 13));

  tft.setTextColor(COL_DIM);
  tft.setCursor(102, 9);
  tft.print(pageIndex + 1);
  tft.print("/");
  tft.print(TOTAL_PAGES);
}

void drawBottomHint(const char* text) {
  tft.drawFastHLine(8, 145, 112, COL_BORDER);
  drawCenteredText(String(text), 149, 1, COL_DIM, 20);
}

// ---- SAYFA 1: Dijital Kimlik Karti ----
void drawPageIdentity() {
  fastFillScreen(COL_BG);
  drawTopBar(cfg.status.c_str(), 0, COL_ONLINE);

  // Monogram / Rozet kutusu
  tft.fillRoundRect(46, 28, 36, 36, 8, COL_ELEVATED);
  tft.drawRoundRect(46, 28, 36, 36, 8, COL_ACCENT);
  String init = getInitials(cfg.name);
  tft.setTextSize(2);
  tft.setTextColor(COL_TEXT);
  tft.setCursor(53, 39);
  tft.print(init);

  // Isim (akilli tek/iki satir)
  String cleanName = toAscii(cfg.name);
  cleanName.trim();
  int sp = cleanName.indexOf(' ');
  if (cleanName.length() <= 10 || sp < 0) {
    drawCenteredText(cleanName, 72, 2, COL_TEXT, 10);
  } else {
    String first = cleanName.substring(0, sp);
    String rest  = cleanName.substring(sp + 1);
    drawCenteredText(first, 69, 2, COL_TEXT, 10);
    drawCenteredText(rest,  87, 1, COL_TEXT, 19);
  }

  // Bilgi karti
  tft.fillRoundRect(8, 100, 112, 38, 5, COL_SURFACE);
  tft.fillRect(8, 100, 3, 38, COL_ACCENT);

  tft.setTextSize(1);
  tft.setTextColor(COL_TEXT);
  tft.setCursor(16, 106);
  tft.print(truncateText(toAscii(cfg.title), 17));

  tft.setTextColor(COL_MUTED);
  tft.setCursor(16, 118);
  tft.print(truncateText(toAscii(cfg.org), 17));

  tft.setTextColor(COL_DIM);
  tft.setCursor(16, 128);
  tft.print(truncateText(toAscii(cfg.handle), 17));

  drawBottomHint("BOOT:Gec | 3s:Ayar");
}

// ---- SAYFA 2: QR Kod Karti (ESP32 Dahili esp_qrcode API) ----
static void drawQrToTft(esp_qrcode_handle_t qrcode) {
  int qrSize = esp_qrcode_get_size(qrcode);
  if (qrSize <= 0) return;

  int scale = 104 / qrSize;
  if (scale < 1) scale = 1;
  if (scale > 4) scale = 4;

  int qrPixelSize = qrSize * scale;
  int pad = 7;
  int boxSize = qrPixelSize + pad * 2;
  if (boxSize > 118) {
    pad = (118 - qrPixelSize) / 2;
    if (pad < 3) pad = 3;
    boxSize = qrPixelSize + pad * 2;
  }

  int boxX = (128 - boxSize) / 2;
  int boxY = 25 + (108 - boxSize) / 2;
  if (boxY < 24) boxY = 24;

  tft.fillRoundRect(boxX, boxY, boxSize, boxSize, 4, ST77XX_WHITE);

  int startX = boxX + pad;
  int startY = boxY + pad;
  // ~450 ayri SPI islemini TEK SPI transaction icine al (~5x daha hizli QR cizimi!)
  tft.startWrite();
  for (int y = 0; y < qrSize; y++) {
    for (int x = 0; x < qrSize; x++) {
      if (esp_qrcode_get_module(qrcode, x, y)) {
        tft.writeFillRect(startX + x * scale, startY + y * scale, scale, scale, ST77XX_BLACK);
      }
    }
  }
  tft.endWrite();
}

void drawPageQR() {
  fastFillScreen(COL_BG);
  drawTopBar("QR CODE", 1, COL_ACCENT);

  String url = cfg.qrUrl;
  url.trim();
  if (url.length() == 0) url = "https://github.com";

  esp_qrcode_config_t qrCfg = ESP_QRCODE_CONFIG_DEFAULT();
  qrCfg.display_func = drawQrToTft;
  esp_qrcode_generate(&qrCfg, url.c_str());

  drawCenteredText(cfg.qrLabel, 134, 1, COL_TEXT, 20);
  drawBottomHint("Kamerayla Tarat");
}

// ---- SAYFA 3: Canli RotaElo & Gunun Ozel Gorevleri ----
void drawQuestHeaderBlock() {
  // Ust serit: FACEIT Level rozeti + buyuk ELO + LIVE/OFF ikonu (y: 23..49)
  tft.fillRoundRect(6, 23, 116, 26, 5, COL_SURFACE);
  tft.drawRoundRect(6, 23, 116, 26, 5, COL_BORDER);

  // Sol: Level rozeti (1-10)
  int lvl = constrain(cfg.faceitLvl, 1, 10);
  tft.fillRoundRect(9, 26, 20, 20, 4, COL_FACEIT);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  if (lvl >= 10) tft.setCursor(13, 32);
  else           tft.setCursor(16, 32);
  tft.print(lvl);

  // Orta: Buyuk ELO degeri
  tft.setTextSize(2);
  tft.setTextColor(COL_TEXT);
  tft.setCursor(33, 29);
  tft.print(truncateText(String(cfg.faceitElo), 4));

  // Sag: Kucuk LIVE veya OFF ikonu
  tft.fillRoundRect(85, 29, 34, 14, 3, COL_ELEVATED);
  if (questState.online) {
    tft.fillCircle(90, 36, 2, COL_ONLINE);
    tft.setTextSize(1);
    tft.setTextColor(COL_ONLINE);
    tft.setCursor(95, 32);
    tft.print("LIVE");
  } else {
    tft.fillCircle(90, 36, 2, COL_DIM);
    tft.setTextSize(1);
    tft.setTextColor(COL_DIM);
    tft.setCursor(96, 32);
    tft.print("OFF");
  }
}

String lastPomoDrawnState = "";
String lastPomoDrawnLabel = "";
String lastFullGifId      = "";

// ---- TAM EKRAN (128x160 DIKEY) BEKLEME GIF MOTORU (2 dk hareketsizlikte acilir) ----
#ifdef HAS_CUSTOM_PROGMEM_GIF
void drawFullscreenCustomGif(uint8_t frame) {
  const uint8_t f = frame % GENGAR_FRAMES;
  // 4 satiri (512 px = 1 KB) onceden byte-swapped tek SPI burst'uyla bas (160 -> 40 transfer!)
  static uint16_t chunkBuf[GENGAR_W * 4];

  tft.startWrite();
  tft.setAddrWindow(0, 0, GENGAR_W, GENGAR_H);
  for (uint16_t y = 0; y < GENGAR_H; y += 4) {
    uint16_t rows = (y + 4 <= GENGAR_H) ? 4 : (GENGAR_H - y);
    uint32_t outIdx = 0;
    for (uint16_t r = 0; r < rows; r++) {
      uint32_t rowBase = (uint32_t)(y + r) * GENGAR_W;
      for (uint16_t x = 0; x < GENGAR_W; x++) {
        uint8_t idx = pgm_read_byte(&GENGAR_FRAME_DATA[f][rowBase + x]);
        uint16_t c = pgm_read_word(&GENGAR_PALETTE[idx]);
        chunkBuf[outIdx++] = (uint16_t)((c << 8) | (c >> 8));
      }
    }
    tft.writePixels(chunkBuf, outIdx, true, true);
  }
  tft.endWrite();
}
#endif

void drawFullscreenFallbackAnim(uint8_t frame, bool firstDraw) {
  if (firstDraw) {
    fastFillScreen(COL_BG);
    tft.drawRoundRect(4, 4, 120, 152, 8, COL_BORDER);
  }
  // Yalnizca orta animasyon penceresini guncelle (tam ekran fillScreen YOK)
  tft.fillRect(10, 44, 108, 74, COL_BG);

  if (cfg.idleGifId == "waveform") {
    tft.drawFastHLine(14, 82, 100, COL_SURFACE);
    static const uint8_t waveLut[12] = { 10, 18, 28, 36, 30, 20, 12, 17, 26, 34, 24, 14 };
    for (int i = 0; i < 9; i++) {
      uint8_t h = waveLut[(frame + i * 2) % 12];
      int bx = 16 + i * 11;
      uint16_t col = (i % 3 == 0) ? COL_ACCENT : COL_ONLINE;
      tft.fillRoundRect(bx, 104 - h, 7, h, 2, col);
    }
    if (firstDraw) drawCenteredText("WAVEFORM", 132, 1, COL_DIM, 18);
  } else if (cfg.idleGifId == "coffee") {
    int kx = 48, ky = 78;
    tft.fillRoundRect(kx, ky, 28, 24, 4, COL_ELEVATED);
    tft.drawRoundRect(kx, ky, 28, 24, 4, COL_MUTED);
    tft.drawRoundRect(kx + 27, ky + 5, 7, 13, 3, COL_MUTED);
    tft.fillRect(kx + 3, ky + 3, 22, 4, COL_FACEIT);
    for (int s = 0; s < 3; s++) {
      int bx = kx + 6 + s * 8;
      int phase = (frame + s * 2) % 6;
      int shift = (phase < 3) ? 2 : -2;
      int topY = ky - 18 + (phase % 4);
      tft.drawLine(bx, ky - 3, bx + shift, topY + 7, COL_DIM);
      tft.drawLine(bx + shift, topY + 7, bx - shift, topY, COL_MUTED);
    }
    if (firstDraw) drawCenteredText("MOLA MODU", 132, 1, COL_DIM, 18);
  } else if (cfg.idleGifId == "radar") {
    int rx = 64, ry = 80;
    tft.drawCircle(rx, ry, 28, COL_BORDER);
    tft.drawCircle(rx, ry, 16, COL_SURFACE);
    tft.drawFastHLine(rx - 28, ry, 57, COL_SURFACE);
    tft.drawFastVLine(rx, ry - 28, 57, COL_SURFACE);
    float ang = (frame * 30.0f) * 0.0174533f;
    int tx = rx + (int)(cosf(ang) * 26.0f);
    int ty = ry + (int)(sinf(ang) * 26.0f);
    tft.drawLine(rx, ry, tx, ty, COL_ONLINE);
    tft.fillCircle(rx, ry, 2, COL_ONLINE);
    uint16_t blipCol = (frame >= 9 || frame <= 1) ? COL_FACEIT : COL_BORDER;
    tft.fillCircle(rx + 14, ry - 9, 3, blipCol);
    if (firstDraw) drawCenteredText("STANDBY", 132, 1, COL_DIM, 18);
  } else {
    // cyber_cat (tam ekran ortali)
    int cx = 46, cy = 74;
    tft.fillTriangle(cx + 2, cy, cx + 8, cy - 10, cx + 14, cy, COL_MUTED);
    tft.fillTriangle(cx + 22, cy, cx + 28, cy - 10, cx + 34, cy, COL_MUTED);
    tft.fillRoundRect(cx, cy, 36, 22, 6, COL_ELEVATED);
    tft.drawRoundRect(cx, cy, 36, 22, 6, COL_MUTED);
    int tailShift = (frame % 6 < 3) ? (frame % 3) * 3 : (5 - (frame % 6)) * 3;
    tft.drawLine(cx + 36, cy + 16, cx + 46, cy + 12 - tailShift, COL_MUTED);
    bool blink = (frame == 5 || frame == 6 || frame == 11);
    if (blink) {
      tft.drawFastHLine(cx + 8,  cy + 9, 5, COL_ACCENT);
      tft.drawFastHLine(cx + 22, cy + 9, 5, COL_ACCENT);
    } else {
      tft.fillRect(cx + 8,  cy + 7, 5, 4, COL_ACCENT);
      tft.fillRect(cx + 22, cy + 7, 5, 4, COL_ACCENT);
    }
    tft.fillRect(cx + 16, cy + 13, 4, 2, COL_FACEIT);
    int zOff = (frame % 6);
    tft.setTextSize(1);
    tft.setTextColor(COL_DIM);
    tft.setCursor(86, 62 - zOff);
    tft.print("z");
    tft.setTextColor(COL_ACCENT);
    tft.setCursor(96, 54 - (zOff / 2));
    tft.print("Z");
    if (firstDraw) drawCenteredText("BEKLEME", 132, 1, COL_DIM, 18);
  }
}

void drawFullscreenIdleGif(bool firstDraw) {
  bool idChanged = (lastFullGifId != cfg.idleGifId);
  lastFullGifId = cfg.idleGifId;

#ifdef HAS_CUSTOM_PROGMEM_GIF
  if (cfg.idleGifId == "gengar") {
    drawFullscreenCustomGif(questState.gifFrame);
    return;
  }
#endif
  drawFullscreenFallbackAnim(questState.gifFrame, firstDraw || idChanged);
}

// ---- SAYFA 3 ORTA BLOK: SAF POMODORO SAYACI (GIF yok, sadece sayac!) ----
void drawQuestPomoBlock(bool fullBox) {
  uint16_t stripCol = COL_DIM;
  const char* trState = "BOSTA";
  String s = questState.pomoState;
  s.toLowerCase();

  if (isPomodoroActive()) {
    if (s == "paused" || s == "durdu") {
      stripCol = COL_WARN;
      trState = "DURDU";
    } else if (questState.isBreakPhase || s == "break" || s == "mola") {
      stripCol = COL_ONLINE;
      trState = "MOLA";
    } else {
      stripCol = COL_ACCENT;
      trState = "ODAK";
    }
  }

  String lbl = truncateText(toAscii(questState.pomoLabel), 11);
  if (lbl.length() == 0) lbl = "45/15";

  bool needBox = fullBox || (lastPomoDrawnState != String(trState)) || (lastPomoDrawnLabel != lbl);
  lastPomoDrawnState = trState;
  lastPomoDrawnLabel = lbl;

  if (needBox) {
    tft.fillRoundRect(6, 53, 116, 48, 5, COL_SURFACE);
    tft.fillRect(6, 53, 3, 48, stripCol);

    tft.setTextSize(1);
    tft.setTextColor(stripCol);
    tft.setCursor(14, 57);
    tft.print(trState);

    int lblW = lbl.length() * 6;
    tft.setTextColor(COL_MUTED);
    tft.setCursor(118 - lblW, 57);
    tft.print(lbl);
  } else {
    tft.fillRect(24, 68, 80, 18, COL_SURFACE);
  }

  int dispSec = isPomodoroActive() ? questState.pomoRemSec : 0;
  int mins = dispSec / 60;
  int secs = dispSec % 60;
  char tbuf[10];
  snprintf(tbuf, sizeof(tbuf), "%02d:%02d", mins, secs);
  drawCenteredText(String(tbuf), 70, 2, COL_TEXT, 8);

  int barX = 14, barY = 91, barW = 102, barH = 5;
  tft.fillRoundRect(barX, barY, barW, barH, 2, COL_BG);
  if (isPomodoroActive()) {
    int tot = questState.pomoTotalSec > 0 ? questState.pomoTotalSec : 1;
    int elapsed = tot - questState.pomoRemSec;
    if (elapsed < 0) elapsed = 0;
    if (elapsed > tot) elapsed = tot;
    int fillW = (barW * elapsed) / tot;
    if (fillW > 0) {
      if (fillW < 4) fillW = 4;
      tft.fillRoundRect(barX, barY, fillW, barH, 2, stripCol);
    }
  }
}

void drawQuestTasksBlock() {
  // Alt blok: Yalnizca o gune ozel gorevler (y: 105..158, max 3 satir)
  tft.fillRect(0, 104, 128, 56, COL_BG);
  tft.drawFastHLine(6, 105, 116, COL_BORDER);

  tft.setTextSize(1);
  tft.setTextColor(COL_DIM);
  tft.setCursor(8, 109);
  tft.print("OZEL GOREVLER");

  if (cfg.taskCount <= 0) {
    drawCenteredText("Bugun ozel gorev yok", 130, 1, COL_MUTED, 20);
    return;
  }

  int yPos = 121;
  for (int i = 0; i < cfg.taskCount && i < MAX_SPECIAL_TASKS; i++) {
    tft.fillCircle(10, yPos + 3, 2, COL_FACEIT);
    tft.setTextSize(1);
    tft.setTextColor(COL_TEXT);
    tft.setCursor(16, yPos);
    tft.print(truncateText(toAscii(cfg.tasks[i]), 18));
    yPos += 12;
  }
}

void drawPageQuestDay(bool fullRedraw) {
  if (fullRedraw) {
    fastFillScreen(COL_BG);
    drawTopBar("ROTAELO", 2, questState.online ? COL_ONLINE : COL_FACEIT);
    drawQuestHeaderBlock();
    drawQuestPomoBlock(true);
    drawQuestTasksBlock();
  } else {
    if (questState.dirtyHeader) {
      drawTopBar("ROTAELO", 2, questState.online ? COL_ONLINE : COL_FACEIT);
      drawQuestHeaderBlock();
    }
    if (questState.dirtyPomo) {
      drawQuestPomoBlock(false);
    }
    if (questState.dirtyTasks) {
      drawQuestTasksBlock();
    }
  }
  questState.dirtyHeader = false;
  questState.dirtyPomo   = false;
  questState.dirtyTasks  = false;
}

// ---- SAYFA 4: Bambu Lab P2S Canli Baski Takibi (Titremesiz Kismi Cizim) ----
int  lastBambuViewMode = -1; // -1: bilinmiyor, 0: ayar yok, 1: baglanti bekliyor, 2: aktif veri
bool lastBambuUsbMode  = false;

void drawPageBambu(bool fullRedraw) {
  BambuLiveState bSnap = getBambuStateSnapshot(true);
  bool activeLink = bSnap.connected || (bSnap.usbMode && bSnap.hasData);
  int viewMode = 2;
  if (!bSnap.hasData && (!hasBambuConfig() || cfg.wifiSsid.length() == 0)) {
    viewMode = 0;
  } else if (!activeLink || !bSnap.hasData) {
    viewMode = 1;
  }

  uint16_t stateCol = COL_DIM;
  const char* stateLabel = "BEKLIYOR";
  if (viewMode == 2) {
    if (strcmp(bSnap.gcodeState, "RUNNING") == 0) {
      stateCol = COL_ONLINE;
      stateLabel = "YAZDIRILIYOR";
    } else if (strcmp(bSnap.gcodeState, "PAUSE") == 0) {
      stateCol = COL_WARN;
      stateLabel = "DURAKLATILDI";
    } else if (strcmp(bSnap.gcodeState, "FINISH") == 0) {
      stateCol = COL_ACCENT;
      stateLabel = "TAMAMLANDI";
    } else if (strcmp(bSnap.gcodeState, "PREPARE") == 0) {
      stateCol = COL_WARN;
      stateLabel = "HAZIRLANIYOR";
    } else if (strcmp(bSnap.gcodeState, "FAILED") == 0) {
      stateCol = COL_DANGER;
      stateLabel = "BASKI HATASI";
    } else {
      stateCol = COL_MUTED;
      stateLabel = "BASKIDA DEGIL";
    }
  }

  bool needClear = fullRedraw || (viewMode != lastBambuViewMode);
  lastBambuViewMode = viewMode;

  if (fullRedraw) {
    fastFillScreen(COL_BG);
  }
  drawTopBar("BAMBU P2S", 3, stateCol);

  if (needClear && !fullRedraw) {
    fastFillRect(0, 22, 128, 138, COL_BG);
  }

  // Durum A: Ayar yapilmamis ve USB verisi de yok
  if (viewMode == 0) {
    tft.fillRoundRect(8, 34, 112, 86, 6, COL_SURFACE);
    tft.drawRoundRect(8, 34, 112, 86, 6, COL_BORDER);
    drawCenteredText("P2S Ayari Yok", 46, 1, COL_TEXT, 18);
    drawCenteredText("BOOT 3sn basili tut", 66, 1, COL_MUTED, 19);
    drawCenteredText("192.168.4.1'den", 80, 1, COL_ACCENT, 19);
    drawCenteredText("Wi-Fi + P2S gir", 94, 1, COL_MUTED, 19);
    drawBottomHint("veya USB JSON at");
    return;
  }

  // Durum B: Ayarlar var ama henuz baglanti/veri yok
  if (viewMode == 1) {
    tft.fillRoundRect(8, 34, 112, 86, 6, COL_SURFACE);
    tft.drawRoundRect(8, 34, 112, 86, 6, COL_BORDER);
    drawCenteredText("P2S Baglanti", 48, 1, COL_TEXT, 18);
    drawCenteredText("Bekleniyor...", 62, 1, COL_WARN, 18);

    tft.setTextSize(1);
    tft.setTextColor(COL_MUTED);
    tft.setCursor(16, 86);
    tft.print("Wi-Fi: ");
    if (gWifiConnected) {
      tft.setTextColor(COL_ONLINE);
      tft.print("Bagli");
    } else {
      tft.setTextColor(COL_DIM);
      tft.print("Araniyor");
    }
    tft.setTextColor(COL_DIM);
    tft.setCursor(16, 100);
    tft.print(truncateText(cfg.bambuIp, 16));

    drawBottomHint("Otomatik dener");
    return;
  }

  // Durum C: Bagli — sadece 3 karti kendi icinde yenile (sifir tam ekran titremesi)
  // 1. Durum basligi + dosya adi (y: 24..48)
  tft.fillRoundRect(6, 24, 116, 24, 4, COL_SURFACE);
  tft.fillRect(6, 24, 3, 24, stateCol);
  tft.setTextSize(1);
  tft.setTextColor(stateCol);
  tft.setCursor(13, 27);
  tft.print(stateLabel);

  tft.setTextColor(COL_MUTED);
  tft.setCursor(13, 37);
  const char* fname = (strcmp(bSnap.gcodeState, "IDLE") == 0)
                      ? "Yazici hazir"
                      : (bSnap.subtaskName[0] != '\0' ? bSnap.subtaskName : "Baski");
  tft.print(truncateText(String(fname), 18));

  // 2. Orta kart: Yuzde + Kalan sure + Ilerleme bari (y: 52..98)
  tft.fillRoundRect(6, 52, 116, 46, 5, COL_SURFACE);
  tft.drawRoundRect(6, 52, 116, 46, 5, COL_BORDER);

  if (strcmp(bSnap.gcodeState, "IDLE") == 0) {
    drawCenteredText("Baskida Degil", 69, 1, COL_MUTED, 18);
  } else {
    char pctBuf[8];
    snprintf(pctBuf, sizeof(pctBuf), "%d%%", bSnap.percent);
    tft.setTextSize(2);
    tft.setTextColor(COL_TEXT);
    tft.setCursor(13, 60);
    tft.print(pctBuf);

    String remStr = formatRemainingMin(bSnap.remMin);
    tft.setTextSize(1);
    tft.setTextColor(COL_DIM);
    tft.setCursor(70, 58);
    tft.print("KALAN");
    tft.setTextColor(COL_TEXT);
    tft.setCursor(70, 69);
    tft.print(truncateText(remStr, 9));

    int barX = 12, barY = 85, barW = 104, barH = 7;
    tft.fillRoundRect(barX, barY, barW, barH, 3, COL_BG);
    int fillW = (barW * bSnap.percent) / 100;
    if (fillW > 0) {
      if (fillW < 5) fillW = 5;
      tft.fillRoundRect(barX, barY, fillW, barH, 3, stateCol);
    }
  }

  // 3. Alt kartlar: Nozzle & Tabla sicakliklari (y: 102..141)
  tft.fillRoundRect(6, 102, 56, 39, 5, COL_SURFACE);
  tft.drawRoundRect(6, 102, 56, 39, 5, COL_BORDER);
  tft.setTextSize(1);
  tft.setTextColor(COL_MUTED);
  tft.setCursor(14, 106);
  tft.print("NOZZLE");

  char tempBuf[16];
  snprintf(tempBuf, sizeof(tempBuf), "%d/%dC", bSnap.nozTemp, bSnap.nozTarget);
  tft.setTextColor(bSnap.nozTemp > 50 ? COL_FACEIT : COL_TEXT);
  tft.setCursor(10, 122);
  tft.print(truncateText(String(tempBuf), 9));

  tft.fillRoundRect(66, 102, 56, 39, 5, COL_SURFACE);
  tft.drawRoundRect(66, 102, 56, 39, 5, COL_BORDER);
  tft.setTextSize(1);
  tft.setTextColor(COL_MUTED);
  tft.setCursor(78, 106);
  tft.print("TABLA");

  snprintf(tempBuf, sizeof(tempBuf), "%d/%dC", bSnap.bedTemp, bSnap.bedTarget);
  tft.setTextColor(bSnap.bedTemp > 45 ? COL_WARN : COL_TEXT);
  tft.setCursor(71, 122);
  tft.print(truncateText(String(tempBuf), 9));

  if (needClear || (bSnap.usbMode != lastBambuUsbMode)) {
    lastBambuUsbMode = bSnap.usbMode;
    fastFillRect(0, 144, 128, 16, COL_BG);
    drawBottomHint(bSnap.usbMode ? "Kaynak: USB Seri" : "Kaynak: LAN MQTT");
  }
}

// ---- SAYFA 5: Spotify / Apple Music Tarzi Canli Now Playing (72x72 Album Kapagi) ----
uint16_t getMusicAccentColor() {
  if (mediaState.accentColor != 0) return mediaState.accentColor;
  return (mediaState.source == "spotify") ? COL_SPOTIFY : COL_MUSIC;
}

// Sifir heap tahsisli, titremesiz (opak arka planli) yatay akan baslik cizimi
void drawMusicTitleLine(bool clearSides = false) {
  const char* src = (mediaState.cleanTitle[0] != '\0') ? mediaState.cleanTitle : "Bilinmeyen Parca";
  int len = (mediaState.cleanTitleLen > 0) ? mediaState.cleanTitleLen : (int)strlen(src);

  if (clearSides) {
    fastFillRect(4, 101, 120, 11, COL_BG);
  }

  tft.setTextSize(1);
  tft.setTextColor(COL_TEXT, COL_BG);
  if (len <= 19) {
    if (!clearSides) fastFillRect(4, 101, 120, 11, COL_BG);
    int x = (128 - len * 6) / 2;
    if (x < 4) x = 4;
    tft.setCursor(x, 103);
    tft.print(src);
  } else {
    static const char sep[8] = "   *   ";
    int cycle = len + 7;
    int off = mediaState.scrollOffset % cycle;
    char slice[20];
    for (int i = 0; i < 19; i++) {
      int idx = (off + i) % cycle;
      slice[i] = (idx < len) ? src[idx] : sep[idx - len];
    }
    slice[19] = '\0';
    tft.setCursor(7, 103);
    tft.print(slice);
  }
}

void drawMusicArtistLine() {
  fastFillRect(4, 114, 120, 11, COL_BG);
  const char* artist = (mediaState.cleanArtist[0] != '\0') ? mediaState.cleanArtist : "APPLE MUSIC";
  int len = (int)strlen(artist);
  char buf[20];
  if (len <= 19) {
    strcpy(buf, artist);
  } else {
    memcpy(buf, artist, 17);
    buf[17] = '.'; buf[18] = '.'; buf[19] = '\0';
    len = 19;
  }
  int x = (128 - len * 6) / 2;
  if (x < 4) x = 4;
  tft.setTextSize(1);
  tft.setTextColor(COL_MUTED, COL_BG);
  tft.setCursor(x, 116);
  tft.print(buf);
}

void drawMusicEqualizer() {
  static const uint8_t eqLut[8][4] = {
    { 3, 8, 5, 9 },
    { 7, 4, 9, 5 },
    { 4, 9, 6, 3 },
    { 8, 5, 4, 8 },
    { 5, 7, 9, 4 },
    { 9, 4, 6, 7 },
    { 3, 8, 4, 6 },
    { 7, 6, 8, 4 }
  };
  int bx0 = 54, byBase = 152;
  tft.fillRect(bx0, 141, 20, 12, COL_BG);
  if (!mediaState.playing) {
    tft.fillRect(60, 143, 2, 8, COL_DIM);
    tft.fillRect(65, 143, 2, 8, COL_DIM);
    return;
  }
  uint16_t acc = getMusicAccentColor();
  for (int i = 0; i < 4; i++) {
    uint8_t h = eqLut[mediaState.eqFrame % 8][i];
    tft.fillRect(bx0 + i * 5, byBase - h, 3, h, (i % 2 == 0) ? acc : COL_TEXT);
  }
}

void drawMusicProgressBlock() {
  uint16_t acc = getMusicAccentColor();
  int barX = 10, barY = 132, barW = 108, barH = 4;
  tft.fillRect(6, 129, 116, 11, COL_BG);
  tft.fillRoundRect(barX, barY, barW, barH, 2, COL_SURFACE);

  if (mediaState.durSec > 0) {
    int clampedPos = constrain(mediaState.posSec, 0, mediaState.durSec);
    int fillW = (barW * clampedPos) / mediaState.durSec;
    if (fillW > 0) {
      if (fillW < 3) fillW = 3;
      tft.fillRoundRect(barX, barY, fillW, barH, 2, mediaState.playing ? acc : COL_MUTED);
      tft.fillCircle(barX + fillW, barY + 2, 2, COL_TEXT);
    }
  }

  char pBuf[10], dBuf[10];
  snprintf(pBuf, sizeof(pBuf), "%d:%02d  ", mediaState.posSec / 60, mediaState.posSec % 60);
  snprintf(dBuf, sizeof(dBuf), "  %d:%02d", mediaState.durSec / 60, mediaState.durSec % 60);

  tft.setTextSize(1);
  tft.setTextColor(COL_TEXT, COL_BG);
  tft.setCursor(10, 143);
  tft.print(pBuf);

  int dW = (int)strlen(dBuf) * 6;
  tft.setTextColor(COL_DIM, COL_BG);
  tft.setCursor(118 - dW, 143);
  tft.print(dBuf);
}

void drawMusicCoverBox(bool borderOnly = false) {
  uint16_t acc = getMusicAccentColor();
  // Dinamik kapak vurgu cercevesi (76x76, icinde 72x72 gercek kapak)
  tft.drawRoundRect(26, 23, ART_SIZE + 4, ART_SIZE + 4, 4, mediaState.playing ? acc : COL_BORDER);
  tft.drawRect(27, 24, ART_SIZE + 2, ART_SIZE + 2, COL_BG);
  if (borderOnly) return;

  if (mediaState.artId > 0 && albumArtId == mediaState.artId && (albumArtReady || albumArtRowsRx > 0)) {
    // Tek SPI burst'uyla tum 72x72 kapagi ~3 ms'de bas!
    tft.startWrite();
    tft.setAddrWindow(28, 25, ART_SIZE, ART_SIZE);
    tft.writePixels(albumArtBuf, (uint32_t)ART_SIZE * ART_SIZE);
    tft.endWrite();
  } else {
    // Kapak gelene kadar sik plak / nota yer tutucusu
    fastFillRect(28, 25, ART_SIZE, ART_SIZE, COL_SURFACE);
    tft.drawCircle(64, 61, 22, COL_ELEVATED);
    tft.drawCircle(64, 61, 14, COL_BORDER);
    tft.fillCircle(59, 66, 4, acc);
    tft.drawFastVLine(63, 50, 16, acc);
    tft.drawFastHLine(63, 50, 9, acc);
    tft.drawFastVLine(72, 50, 12, acc);
    tft.fillCircle(68, 62, 4, acc);
  }
}

void drawPageMusic(bool fullRedraw) {
  uint16_t dotCol = mediaState.playing ? getMusicAccentColor() : (mediaState.hasTrack ? COL_WARN : COL_DIM);
  const char* topTitle = (mediaState.source == "spotify") ? "SPOTIFY" : "APPLE MUSIC";

  if (fullRedraw || mediaState.dirtyLayout) {
    if (fullRedraw) {
      fastFillScreen(COL_BG);
    } else {
      fastFillRect(0, 22, 128, 138, COL_BG);
    }
    drawTopBar(topTitle, 4, dotCol);

    if (!mediaState.hasTrack) {
      tft.fillRoundRect(8, 34, 112, 90, 6, COL_SURFACE);
      tft.drawRoundRect(8, 34, 112, 90, 6, COL_BORDER);
      tft.fillCircle(58, 64, 4, COL_DIM);
      tft.drawFastVLine(62, 48, 16, COL_DIM);
      tft.drawFastHLine(62, 48, 9, COL_DIM);
      tft.drawFastVLine(71, 48, 12, COL_DIM);
      tft.fillCircle(67, 60, 4, COL_DIM);
      drawCenteredText("Calan Parca Yok", 84, 1, COL_TEXT, 18);
      drawCenteredText("Apple Music / Spotify", 100, 1, COL_DIM, 20);
      drawBottomHint("BOOT:Gec | 3s:Ayar");
      mediaState.dirtyLayout = false;
      mediaState.dirtyMeta   = false;
      mediaState.dirtyTime   = false;
      albumArtDirty = false;
      return;
    }

    drawMusicCoverBox(false);
    albumArtDirty = false;
    drawMusicTitleLine(true);
    drawMusicArtistLine();
    drawMusicProgressBlock();
    drawMusicEqualizer();
  } else if (mediaState.hasTrack) {
    // Kismi guncelleme: meta degisimi ASLA yuklu 72x72 kapagi silmez!
    if (mediaState.dirtyMeta) {
      drawTopBar(topTitle, 4, dotCol);
      bool hasValidArt = (mediaState.artId > 0 && albumArtId == mediaState.artId && (albumArtReady || albumArtRowsRx > 0));
      drawMusicCoverBox(hasValidArt && !albumArtDirty);
      if (!hasValidArt || albumArtDirty) albumArtDirty = false;
      drawMusicTitleLine(true);
      drawMusicArtistLine();
      drawMusicEqualizer();
    } else if (albumArtDirty) {
      drawMusicCoverBox(false);
      albumArtDirty = false;
    }
    if (mediaState.dirtyTime) {
      drawMusicProgressBlock();
    }
  }

  mediaState.dirtyLayout = false;
  mediaState.dirtyMeta   = false;
  mediaState.dirtyTime   = false;
}

// ---- AP MODU BILGI EKRANI ----
void drawPageAPMode() {
  fastFillScreen(COL_BG);
  fastFillRect(0, 0, 128, 23, COL_ACCENT);
  drawCenteredText("WI-FI AYAR MODU", 10, 1, ST77XX_WHITE, 20);

  tft.fillRoundRect(6, 28, 116, 108, 6, COL_SURFACE);
  tft.drawRoundRect(6, 28, 116, 108, 6, COL_BORDER);

  tft.setTextSize(1);
  tft.setTextColor(COL_MUTED);
  tft.setCursor(12, 36);
  tft.print("1. Wi-Fi Agi:");
  tft.setTextColor(COL_TEXT);
  tft.setCursor(12, 48);
  tft.print(AP_SSID);

  tft.setTextColor(COL_MUTED);
  tft.setCursor(12, 64);
  tft.print("2. Sifre:");
  tft.setTextColor(COL_ONLINE);
  tft.setCursor(12, 76);
  tft.print(AP_PASS);

  tft.setTextColor(COL_MUTED);
  tft.setCursor(12, 92);
  tft.print("3. Tarayicida Ac:");
  tft.setTextColor(COL_FACEIT);
  tft.setCursor(12, 104);
  tft.print("192.168.4.1");

  tft.setTextColor(COL_DIM);
  tft.setCursor(12, 122);
  tft.print("Kimlik+WiFi+P2S");

  drawBottomHint("Cikis: BOOT'a bas");
}

void renderCurrentPage() {
  unsigned long t0 = millis();
  gCurrentPage = currentPage;
  if (apMode) {
    drawPageAPMode();
    lastRenderMs = millis() - t0;
    return;
  }
  switch (currentPage) {
    case 0: drawPageIdentity();     break;
    case 1: drawPageQR();           break;
    case 2: drawPageQuestDay(true); break;
    case 3: drawPageBambu(true);    break;
    case 4: drawPageMusic(true);    break;
    default: currentPage = 0; gCurrentPage = 0; drawPageIdentity(); break;
  }
  lastRenderMs = millis() - t0;
}

// ============================================================================
// 10. WI-FI AP WEB YONETIM PANELI (192.168.4.1 — Discord Grisi Koyu Tema)
// ============================================================================
String buildWebPage(bool savedNotice) {
  String html;
  html.reserve(3400);
  html += F(
    "<!DOCTYPE html><html lang='tr'><head>"
    "<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>Dijital Kimlik v1.5</title><style>"
    "*{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif}"
    "body{margin:0;padding:14px;background:#1E1F22;color:#F2F3F5}"
    ".wrap{max-width:460px;margin:0 auto;background:#2B2D31;border:1px solid #3F4147;border-radius:10px;padding:16px}"
    "h1{margin:0 0 4px;font-size:18px}p.sub{margin:0 0 12px;font-size:12px;color:#B5BAC1}"
    "h2{margin:16px 0 6px;font-size:12px;color:#B5BAC1;text-transform:uppercase;letter-spacing:.5px;border-top:1px solid #3F4147;padding-top:12px}"
    "label{display:block;font-size:12px;color:#B5BAC1;margin:8px 0 4px}"
    "input{width:100%;padding:9px 10px;border-radius:6px;border:1px solid #3F4147;background:#1E1F22;color:#F2F3F5;font-size:14px}"
    "input:focus{outline:none;border-color:#5865F2}"
    ".hint{font-size:11px;color:#8E9297;margin-top:3px}"
    ".row{display:flex;gap:10px}.row>div{flex:1}"
    ".btn{margin-top:16px;width:100%;padding:11px;border:0;border-radius:6px;background:#5865F2;color:#fff;font-weight:600;font-size:14px;cursor:pointer}"
    ".btn2{margin-top:8px;width:100%;padding:9px;border:1px solid #4E5058;border-radius:6px;background:#313338;color:#F2F3F5;font-size:13px;cursor:pointer}"
    ".ok{background:#23A55A22;border:1px solid #23A55A;color:#8CE0A9;padding:10px;border-radius:6px;font-size:13px;margin-bottom:12px}"
    "</style></head><body><div class='wrap'>"
    "<h1>Dijital Kimlik Karti v1.5</h1>"
    "<p class='sub'>Tum bilgiler ESP-32S NVS hafizasina kalici kaydedilir.</p>"
  );

  if (savedNotice) {
    html += F("<div class='ok'>Kaydedildi! Cihaz normal moda donuyor...</div>");
  }

  html += F("<form method='POST' action='/save'>");

  html += F("<h2>1. Kimlik Sayfasi</h2>");
  html += "<label>Ad Soyad</label><input name='name' maxlength='24' value='" + htmlEscape(cfg.name) + "'>";
  html += "<label>Unvan / Bolum</label><input name='title' maxlength='24' value='" + htmlEscape(cfg.title) + "'>";
  html += "<label>Okul / Kurum</label><input name='org' maxlength='24' value='" + htmlEscape(cfg.org) + "'>";
  html += "<div class='row'><div><label>Handle</label><input name='handle' maxlength='20' value='" + htmlEscape(cfg.handle) + "'></div>";
  html += "<div><label>Durum</label><input name='status' maxlength='12' value='" + htmlEscape(cfg.status) + "'></div></div>";

  html += F("<h2>2. QR Kod Sayfasi</h2>");
  html += "<label>QR Alt Basligi</label><input name='qr_label' maxlength='20' value='" + htmlEscape(cfg.qrLabel) + "'>";
  html += "<label>QR Linki (GitHub / LinkedIn)</label><input name='qr_url' maxlength='130' value='" + htmlEscape(cfg.qrUrl) + "'>";

  html += F("<h2>3. RotaElo Varsayilan (Offline Onbellek)</h2>");
  html += "<div class='row'><div><label>FACEIT Level (1-10)</label><input name='f_lvl' type='number' min='1' max='10' value='" + String(cfg.faceitLvl) + "'></div>";
  html += "<div><label>FACEIT ELO</label><input name='f_elo' type='number' min='0' max='99999' value='" + String(cfg.faceitElo) + "'></div></div>";
  html += "<label>Bekleme GIF (2 dk sonra tam ekran)</label><select name='idle_gif' style='width:100%;padding:9px 10px;border-radius:6px;border:1px solid #3F4147;background:#1E1F22;color:#F2F3F5;font-size:14px'>";
#ifdef HAS_CUSTOM_PROGMEM_GIF
  html += String("<option value='gengar'")    + (cfg.idleGifId == "gengar"    ? " selected" : "") + ">Custom Sprite (Tam Ekran)</option>";
#endif
  html += String("<option value='waveform'")  + (cfg.idleGifId == "waveform"  ? " selected" : "") + ">EE Dalga (Waveform)</option>";
  html += String("<option value='cyber_cat'") + (cfg.idleGifId == "cyber_cat" ? " selected" : "") + ">Piksel Kedi</option>";
  html += String("<option value='coffee'")    + (cfg.idleGifId == "coffee"    ? " selected" : "") + ">Kahve Buharı</option>";
  html += String("<option value='radar'")     + (cfg.idleGifId == "radar"     ? " selected" : "") + ">Minimal Radar</option></select>";

  html += F("<h2>4. Ev Wi-Fi (Bambu P2S Icin)</h2>");
  html += "<label>Ev Wi-Fi Adi (SSID)</label><input name='w_ssid' maxlength='32' value='" + htmlEscape(cfg.wifiSsid) + "'>";
  html += "<label>Ev Wi-Fi Sifresi</label><input name='w_pass' type='password' maxlength='64' placeholder='";
  html += (cfg.wifiPass.length() > 0 ? "Kayitli (degistirmek icin yaz)" : "Wi-Fi sifresi");
  html += "'>";

  html += F("<h2>5. Bambu Lab P2S (LAN MQTT)</h2>");
  html += "<label>P2S Yerel IP Adresi</label><input name='b_ip' maxlength='20' placeholder='orn. 192.168.1.45' value='" + htmlEscape(cfg.bambuIp) + "'>";
  html += "<label>P2S Seri Numarasi (SN)</label><input name='b_sn' maxlength='24' value='" + htmlEscape(cfg.bambuSerial) + "'>";
  html += "<label>LAN Access Code</label><input name='b_code' type='password' maxlength='16' placeholder='";
  html += (cfg.bambuCode.length() > 0 ? "Kayitli (degistirmek icin yaz)" : "8 haneli LAN Access Code");
  html += "'><div class='hint'>Sifre alanlarini bos birakirsaniz mevcut kayitli deger korunur.</div>";

  html += F("<button class='btn' type='submit'>Kaydet ve Ekrana Don</button></form>");
  html += F("<form method='POST' action='/exit'><button class='btn2' type='submit'>Degistirmeden AP Modundan Cik</button></form>");
  html += F("</div></body></html>");
  return html;
}

void stopAPMode() {
  if (!apMode) return;
  server.stop();
  WiFi.softAPdisconnect(true);
  apMode = false;
  screensaverActive = false;
  lastActivityMs = millis();

  // Yeni Wi-Fi/P2S ayarlarini Core 0 gorevine aktar ve arka plan agini devam ettir
  syncNetConfigFromCfg();
  if (cfg.wifiSsid.length() == 0) {
    WiFi.mode(WIFI_OFF);
  }
  gNetPauseReq = false;
  renderCurrentPage();
}

void startAPMode() {
  if (apMode) return;
  apMode = true;

  // Core 0 TLS/MQTT gorevinin soketini guvenle kapatmasini bekle (race condition sifir!)
  gNetPauseReq = true;
  unsigned long waitStart = millis();
  while (!gNetPaused && (millis() - waitStart < 2200)) {
    vTaskDelay(pdMS_TO_TICKS(10));
  }

  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_POWER_11dBm); // Wi-Fi pik akimini yariya indirir (brownout/reset onler)
  WiFi.softAP(AP_SSID, AP_PASS);
  delay(120);

  if (!webRoutesInit) {
    webRoutesInit = true;

    server.on("/", HTTP_GET, []() {
      server.send(200, "text/html; charset=utf-8", buildWebPage(false));
    });

    server.on("/save", HTTP_POST, []() {
      if (server.hasArg("name"))     cfg.name        = server.arg("name").substring(0, 24);
      if (server.hasArg("title"))    cfg.title       = server.arg("title").substring(0, 24);
      if (server.hasArg("org"))      cfg.org         = server.arg("org").substring(0, 24);
      if (server.hasArg("handle"))   cfg.handle      = server.arg("handle").substring(0, 20);
      if (server.hasArg("status"))   cfg.status      = server.arg("status").substring(0, 12);
      if (server.hasArg("qr_label")) cfg.qrLabel     = server.arg("qr_label").substring(0, 20);
      if (server.hasArg("qr_url"))   cfg.qrUrl       = server.arg("qr_url").substring(0, 130);
      if (server.hasArg("f_lvl"))    cfg.faceitLvl   = constrain(server.arg("f_lvl").toInt(), 1, 10);
      if (server.hasArg("f_elo"))    cfg.faceitElo   = constrain(server.arg("f_elo").toInt(), 0, 99999);
      if (server.hasArg("idle_gif")) cfg.idleGifId   = normalizeIdleGifId(server.arg("idle_gif"));
      if (server.hasArg("w_ssid"))   cfg.wifiSsid    = server.arg("w_ssid").substring(0, 32);
      if (server.hasArg("w_pass") && server.arg("w_pass").length() > 0) {
        cfg.wifiPass = server.arg("w_pass").substring(0, 64);
      }
      if (server.hasArg("b_ip"))     cfg.bambuIp     = server.arg("b_ip").substring(0, 20);
      if (server.hasArg("b_sn"))     cfg.bambuSerial = server.arg("b_sn").substring(0, 24);
      if (server.hasArg("b_code") && server.arg("b_code").length() > 0) {
        cfg.bambuCode = server.arg("b_code").substring(0, 16);
      }
      cfg.wifiSsid.trim();
      cfg.bambuIp.trim();
      cfg.bambuSerial.trim();

      saveConfig();
      server.sendHeader("Connection", "close");
      server.send(200, "text/html; charset=utf-8", buildWebPage(true));
      delay(1200);
      stopAPMode();
    });

    server.on("/exit", HTTP_POST, []() {
      server.sendHeader("Connection", "close");
      server.send(200, "text/plain", "AP modu kapatiliyor...");
      delay(500);
      stopAPMode();
    });
  }

  server.begin();
  Serial.print("AP modu acildi -> SSID: ");
  Serial.print(AP_SSID);
  Serial.print(" | IP: ");
  Serial.println(WiFi.softAPIP());

  drawPageAPMode();
}

// ============================================================================
// 11. SETUP, ANLIK BOOT KONTROLU VE CIFT CEKIRDEKLI ANA LOOP (Core 1 = UI/USB)
// ============================================================================
void handleBootShortTap(unsigned long now) {
  lastActivityMs = now;
  pendingPageSwitch = -1; // Kullanici manuel tus bastiysa bekleyen oto-gecisi iptal et
  if (apMode) {
    stopAPMode();
  } else if (screensaverActive) {
    screensaverActive = false;
    renderCurrentPage();
  } else {
    currentPage = (currentPage + 1) % TOTAL_PAGES;
    renderCurrentPage();
  }
}

void processBootButton() {
  unsigned long now = millis();
  bool isDown = (digitalRead(BTN_BOOT) == LOW);
  if (isDown && !btnPressed) {
    btnPressed = true;
    longPressHandled = false;
    btnDownTime = now;
    lastActivityMs = now;
    bootIrqCount = 0;
  } else if (isDown && btnPressed) {
    if (!longPressHandled && elapsedSince(now, btnDownTime, LONG_PRESS_MS)) {
      longPressHandled = true;
      lastActivityMs = now;
      bootIrqCount = 0;
      if (apMode) {
        screensaverActive = false;
        stopAPMode();
      } else if (!screensaverActive && currentPage == 2) {
        // Sayfa 3 (Pomodoro ekrani): 3 sn BOOT -> 1 saatlik (60:00) sayac baslat / aktif sayaci durdur + PC'ye bildir
        if (isPomodoroActive()) {
          questState.localPomo    = false;
          questState.pomoState    = "idle";
          questState.isBreakPhase = false;
          questState.pomoRemSec   = 0;
          questState.pomoTotalSec = 2700;
          questState.pomoLabel    = "45/15";
          questState.dirtyPomo    = true;
          emitLocalPomoEvent("idle", 0, 0, "DeskHub 60dk", questState.localPomoSid);
        } else {
          questState.localPomoSeq++;
          snprintf(questState.localPomoSid, sizeof(questState.localPomoSid), "%04x-%u",
                   (unsigned)questState.bootNonce, (unsigned)questState.localPomoSeq);
          questState.localPomo    = true;
          questState.pomoState    = "running";
          questState.isBreakPhase = false;
          questState.pomoRemSec   = 3600;
          questState.pomoTotalSec = 3600;
          questState.pomoLabel    = "DeskHub 60dk";
          questState.lastTickMs   = now;
          questState.dirtyPomo    = true;
          emitLocalPomoEvent("running", 3600, 3600, "DeskHub 60dk", questState.localPomoSid);
        }
        drawPageQuestDay(false);
      } else {
        screensaverActive = false;
        startAPMode();
      }
    }
  } else if (!isDown && btnPressed) {
    bool shortTap = !longPressHandled && elapsedSince(now, btnDownTime, DEBOUNCE_MS);
    btnPressed = false;
    bootIrqCount = 0;
    if (shortTap) {
      handleBootShortTap(now);
    }
  } else if (!isDown && !btnPressed && bootIrqCount > 0) {
    // SPI cizimi sirasinda hizli basilip birakilan BOOT tiklamasi donanim kesmesinden aninda yakalandi!
    bootIrqCount = 0;
    handleBootShortTap(now);
  }
}

void setup() {
  Serial.setRxBufferSize(8192); // 8 KB UART RX tamponu (sync + 72x72 kapak seritlerinde %0 kayip)
  Serial.begin(115200);
  delay(100);

  // Arka isik (BLK pini D21'deyse acar, 3V3'teyse zararsiz)
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  // Dahili BOOT tusu (GPIO 0) + IRAM donanim kesmesi
  pinMode(BTN_BOOT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN_BOOT), onBootButtonFall, FALLING);

  // Cekirdekler arasi kilit & NVS ayarlari yukle
  bambuMutex = xSemaphoreCreateMutex();
  loadConfig();

  // Canli durum varsayilanlari
  questState.online       = false;
  questState.lastRxMs     = 0;
  questState.pomoState    = "idle";
  questState.isBreakPhase = false;
  questState.pomoRemSec   = 0;
  questState.pomoTotalSec = 2700;
  questState.pomoLabel    = "45/15";
  questState.localPomo          = false;
  questState.localPomoSid[0]    = '\0';
  questState.bootNonce          = (uint16_t)(esp_random() & 0xFFFF);
  questState.localPomoSeq       = 0;
  questState.pendingDoneSid[0]  = '\0';
  questState.pendingDoneMin     = 0;
  questState.pendingDoneRetries = 0;
  questState.lastTickMs         = millis();
  questState.gifFrame     = 0;
  questState.lastGifMs    = millis();
  questState.dirtyHeader  = false;
  questState.dirtyPomo    = false;
  questState.dirtyTasks   = false;

  memset(&bambuState, 0, sizeof(bambuState));
  strcpy(bambuState.gcodeState, "IDLE");
  memset(&netCfgSnap, 0, sizeof(netCfgSnap));
  memset(&core0NetCfg, 0, sizeof(core0NetCfg));
  syncNetConfigFromCfg();

  mediaState.playing      = false;
  mediaState.hasTrack     = false;
  mediaState.source       = "apple";
  mediaState.title        = "";
  mediaState.artist       = "";
  mediaState.cleanTitle[0]  = '\0';
  mediaState.cleanArtist[0] = '\0';
  mediaState.cleanTitleLen  = 0;
  mediaState.posSec       = 0;
  mediaState.durSec       = 0;
  mediaState.artId        = 0;
  mediaState.accentColor  = 0;
  mediaState.lastRxMs     = 0;
  mediaState.lastTickMs   = millis();
  mediaState.eqFrame      = 0;
  mediaState.lastEqMs     = millis();
  mediaState.scrollOffset = 0;
  mediaState.lastScrollMs = millis();
  mediaState.dirtyMeta    = false;
  mediaState.dirtyLayout  = false;
  mediaState.dirtyTime    = false;
  albumArtResetMask();

  // Wi-Fi baslangic durumu (Ev Wi-Fi yoksa kapali kalir)
  if (cfg.wifiSsid.length() > 0) {
    WiFi.mode(WIFI_STA);
  } else {
    WiFi.mode(WIFI_OFF);
  }

  // Unvision 1.8" ST7735S: Green Tab donanim ofseti (_colstart=2, _rowstart=1) + gercek RGB renk sirasi
  lastActivityMs = millis();
  screensaverActive = false;
  tft.initR(TFT_TAB_TYPE);
  tft.setRotation(TFT_ROTATION);
  {
    uint8_t madctlRgb = ST77XX_MADCTL_RGB;
    switch (TFT_ROTATION & 3) {
      case 0: madctlRgb = ST77XX_MADCTL_MX | ST77XX_MADCTL_MY | ST77XX_MADCTL_RGB; break;
      case 1: madctlRgb = ST77XX_MADCTL_MY | ST77XX_MADCTL_MV | ST77XX_MADCTL_RGB; break;
      case 2: madctlRgb = ST77XX_MADCTL_RGB; break;
      case 3: madctlRgb = ST77XX_MADCTL_MX | ST77XX_MADCTL_MV | ST77XX_MADCTL_RGB; break;
    }
    tft.sendCommand(ST77XX_MADCTL, &madctlRgb, 1);
  }
  renderCurrentPage();

  // Wi-Fi STA + Bambu P2S TLS MQTT ag gorevini CORE 0'a ayir (Core 1 UI & BOOT ASLA donmaz!)
  xTaskCreatePinnedToCore(
    bambuNetworkTask,
    "bambu_net",
    8192,
    nullptr,
    1,
    &bambuTaskHandle,
    0
  );

  Serial.printf("{\"ok\":true,\"rx\":\"boot\",\"reset\":%d,\"heap\":%u}\n",
                (int)esp_reset_reason(), (unsigned)ESP.getFreeHeap());
}

void loop() {
  // 0. En yuksek oncelik: BOOT tusunu dongunun EN BASINDA kontrol et (<15 ms tepki!)
  processBootButton();

  // 1. USB Serial JSON koprusu (her zaman non-blocking, BOOT gelirse aninda birakir)
  serialBridgeLoop();
  processBootButton();

  // 2. AP Web Paneli (Core 0 ag gorevi AP acikken duraklatilir, normalde Core 0 bagimsiz calisir)
  if (apMode) {
    server.handleClient();
  }

  // KRITIK: `now` daima serial sonrasinda alinir (unsigned underflow engellenir!)
  unsigned long now = millis();

  // 2b. Serial'dan gelen bekleyen sayfa gecisini tek seferde guvenle uygula
  if (!apMode && pendingPageSwitch >= 0) {
    int target = pendingPageSwitch;
    pendingPageSwitch = -1;
    screensaverActive = false;
    lastActivityMs = now;
    currentPage = target % TOTAL_PAGES;
    renderCurrentPage();
    processBootButton();
    now = millis();
  }

  // 3. RotaElo yerel Pomodoro geri sayimi (kablo koparsa fallback) + Offline zaman asimi
  if (questState.online && elapsedSince(now, questState.lastRxMs, QUEST_OFFLINE_MS)) {
    questState.online = false;
    questState.dirtyHeader = true;
  }
  bool pcStreamingPomo = questState.online && !elapsedSince(now, questState.lastRxMs, 2500);
  if ((!pcStreamingPomo || questState.localPomo) && isPomodoroRunning() && elapsedSince(now, questState.lastTickMs, 1000)) {
    questState.lastTickMs = now;
    questState.pomoRemSec--;
    if (questState.pomoRemSec <= 0) {
      bool wasLocalFocus = questState.localPomo && !questState.isBreakPhase;
      int finishedTotalSec = questState.pomoTotalSec > 0 ? questState.pomoTotalSec : 3600;
      questState.pomoRemSec = 0;
      questState.pomoState  = "idle";
      questState.localPomo  = false;
      lastActivityMs = now;
      if (wasLocalFocus) {
        strncpy(questState.pendingDoneSid, questState.localPomoSid, sizeof(questState.pendingDoneSid) - 1);
        questState.pendingDoneSid[sizeof(questState.pendingDoneSid) - 1] = '\0';
        questState.pendingDoneMin = (finishedTotalSec + 30) / 60;
        questState.pendingDoneRetries = 4;
        emitLocalPomoEvent("completed", 0, finishedTotalSec, "DeskHub 60dk", questState.localPomoSid);
      }
    }
    questState.dirtyPomo = true;
  }

  // 3b. Apple Music / Spotify yerel 1 sn sure ilerletme + ekolayzer + sifir-heap baslik kaydirma
  if (mediaState.playing && elapsedSince(now, mediaState.lastRxMs, QUEST_OFFLINE_MS)) {
    mediaState.playing = false;
    mediaState.dirtyMeta = true;
    mediaState.dirtyTime = true;
  }
  bool pcStreamingMedia = questState.online && !elapsedSince(now, mediaState.lastRxMs, 2500);
  if (!pcStreamingMedia && mediaState.playing && elapsedSince(now, mediaState.lastTickMs, 1000)) {
    mediaState.lastTickMs = now;
    if (mediaState.durSec <= 0 || mediaState.posSec < mediaState.durSec) {
      mediaState.posSec++;
      mediaState.dirtyTime = true;
    }
  }
  // Sayfa 5'te aktif kapak seridi inerken EQ/kaydirmayi 250 ms beklet -> SPI %100 kapaga ayrilsin
  bool artStreamingNow = (lastArtStripMs > 0) && !elapsedSince(now, lastArtStripMs, 250);
  if (!apMode && !screensaverActive && currentPage == 4 && mediaState.playing && mediaState.hasTrack) {
    lastActivityMs = now;
    if (!artStreamingNow) {
      if (elapsedSince(now, mediaState.lastEqMs, 260)) {
        mediaState.lastEqMs = now;
        mediaState.eqFrame = (mediaState.eqFrame + 1) % 8;
        drawMusicEqualizer();
      }
      if (mediaState.cleanTitleLen > 19 && elapsedSince(now, mediaState.lastScrollMs, 300)) {
        mediaState.lastScrollMs = now;
        mediaState.scrollOffset = (mediaState.scrollOffset + 1) % (mediaState.cleanTitleLen + 7);
        drawMusicTitleLine(false);
      }
    }
  }

  // 4. TAM EKRAN BEKLEME GIF (SCREENSAVER) ONCELIK YONETICISI:
  if (!apMode) {
    if (isPomodoroActive()) {
      lastActivityMs = now;
      if (screensaverActive) {
        screensaverActive = false;
        currentPage = 2;
        renderCurrentPage();
      }
    } else {
      if (!screensaverActive && elapsedSince(now, lastActivityMs, IDLE_GIF_TIMEOUT_MS)) {
        screensaverActive = true;
        questState.gifFrame = 0;
        questState.lastGifMs = now;
        drawFullscreenIdleGif(true);
      } else if (screensaverActive && elapsedSince(now, questState.lastGifMs, IDLE_GIF_FRAME_MS)) {
        questState.lastGifMs = now;
#ifdef HAS_CUSTOM_PROGMEM_GIF
        uint8_t maxF = (cfg.idleGifId == "gengar") ? GENGAR_FRAMES : 12;
#else
        uint8_t maxF = 12;
#endif
        questState.gifFrame = (questState.gifFrame + 1) % maxF;
        drawFullscreenIdleGif(false);
      }
    }
  }

  // 5. Normal sayfada sadece degisen alanlari akici ciz (screensaver kapaliysa)
  if (!apMode && !screensaverActive) {
    if (currentPage == 2 && (questState.dirtyHeader || questState.dirtyPomo || questState.dirtyTasks)) {
      drawPageQuestDay(false);
    } else if (currentPage == 3) {
      bool bDirty = false;
      if (bambuMutex) {
        xSemaphoreTake(bambuMutex, portMAX_DELAY);
        bDirty = bambuState.dirty;
        xSemaphoreGive(bambuMutex);
      }
      if (bDirty) drawPageBambu(false);
    } else if (currentPage == 4 && (mediaState.dirtyLayout || mediaState.dirtyMeta || mediaState.dirtyTime || albumArtDirty)) {
      drawPageMusic(false);
    }
  }

  // 6. Cizim sonrasi BOOT kontrolu + yalnizca bostayken 1 ms FreeRTOS yield
  processBootButton();
  if (Serial.available() == 0 && bootIrqCount == 0) {
    vTaskDelay(1);
  }
}
