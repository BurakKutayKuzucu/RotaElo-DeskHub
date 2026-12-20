/*
 * ============================================================================
 * Dijital Kimlik Karti - Adim 1: Ilk Ekran, Renk ve BOOT Tusu Testi
 * ============================================================================
 * Donanim : ESP-32S (30 Pin) + 1.8" TFT LCD (ST7735, 128x160, 8-Pin SPI)
 * Ortam   : Arduino IDE (Kart: "ESP32 Dev Module")
 *
 * Gerekli Kutuphaneler (Arduino IDE -> Library Manager):
 *   1. Adafruit GFX Library (by Adafruit)
 *   2. Adafruit ST7735 and ST7789 Library (by Adafruit)
 *
 * Pin Semasi (8 Kablo F-F Jumper):
 *   TFT GND  -> ESP GND
 *   TFT VCC  -> ESP VIN (TFT arkasinda 3.3V regulator varsa) veya 3V3 (yoksa)
 *   TFT SCK  -> ESP D18 (GPIO 18)
 *   TFT SDA  -> ESP D23 (GPIO 23)
 *   TFT RST  -> ESP D4  (GPIO 4)
 *   TFT DC   -> ESP D2  (GPIO 2)   [A0 / RS]
 *   TFT CS   -> ESP D5  (GPIO 5)
 *   TFT LED  -> ESP 3V3 (veya VCC zaten 3V3 ise D21 / GPIO 21)
 *   BOOT     -> ESP dahili BOOT tusu (GPIO 0)
 * ============================================================================
 */

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

// ---- Pin Tanimlari ----
#define TFT_CS   5
#define TFT_RST  4
#define TFT_DC   2
#define TFT_BL   21   // LED pini D21'e bagliysa arka isigi otomatik acar
#define BTN_BOOT 0    // ESP-32S uzerindeki dahili BOOT tusu

// ---- Ekran Panel Tipi (Tab) ----
// Dogrulanan panel: Unvision 1.8" ST7735S (128x160, BGR, Green Tab)
#define TFT_TAB_TYPE INITR_GREENTAB

// Donanimsal VSPI (SCK=18, MOSI=23) kullanir
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// Discord Grisi tonlari (RGB565)
static const uint16_t COL_BG      = 0x18E4; // #1E1F22
static const uint16_t COL_PANEL   = 0x2966; // #2B2D31
static const uint16_t COL_TEXT    = 0xF79E; // #F2F3F5
static const uint16_t COL_MUTED   = 0xB5D8; // #B5BAC1

int bootPressCount = 0;
bool lastBtnState = HIGH;
unsigned long lastDebounceMs = 0;

void drawTestScreen() {
  tft.fillScreen(COL_BG);

  // En dis kenara 1 px beyaz cerceve:
  // 4 kenar da tam gorunuyorsa TFT_TAB_TYPE ve cozunurluk offseti dogrudur!
  tft.drawRect(0, 0, 128, 160, ST77XX_WHITE);

  // Baslik
  tft.fillRect(6, 6, 116, 24, COL_PANEL);
  tft.setTextColor(COL_TEXT);
  tft.setTextSize(1);
  tft.setCursor(16, 14);
  tft.print("EKRAN TESTI OK!");

  // Renk dogrulama kutulari (RGB vs BGR kontrolu)
  tft.setTextColor(COL_MUTED);
  tft.setCursor(8, 36);
  tft.print("Renkler dogru mu?");

  // KIRMIZI kutu
  tft.fillRoundRect(8, 48, 112, 22, 4, ST77XX_RED);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(38, 55);
  tft.print("KIRMIZI");

  // YESIL kutu
  tft.fillRoundRect(8, 75, 112, 22, 4, ST77XX_GREEN);
  tft.setTextColor(ST77XX_BLACK);
  tft.setCursor(46, 82);
  tft.print("YESIL");

  // MAVI kutu
  tft.fillRoundRect(8, 102, 112, 22, 4, ST77XX_BLUE);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(49, 109);
  tft.print("MAVI");

  // BOOT tus sayaci kutusu
  tft.fillRoundRect(8, 130, 112, 22, 4, COL_PANEL);
  tft.setTextColor(COL_TEXT);
  tft.setCursor(14, 137);
  tft.print("BOOT tusu: ");
  tft.print(bootPressCount);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== Dijital Kimlik Karti: Ekran Testi ===");

  // Arka isik pini (LED pini 3V3'teyse de zarar vermez, D21'deyse isigi yakar)
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  // Dahili BOOT tusu (aktif LOW)
  pinMode(BTN_BOOT, INPUT_PULLUP);

  // ST7735 baslat
  tft.initR(TFT_TAB_TYPE);
  tft.setRotation(0); // 0 = Dikey (128x160). Ekran ters durursa 2 yapin.

  drawTestScreen();

  Serial.println("Ekran cizildi.");
  Serial.println("Kontrol Listesi:");
  Serial.println("  1. KIRMIZI kutu gercekten kirmizi mi? (Maviyse TFT_TAB_TYPE degistir)");
  Serial.println("  2. 4 kenarda ince beyaz cerceve tam gorunuyor mu?");
  Serial.println("  3. BOOT tusuna basinca sayac artiyor mu?");
}

void loop() {
  bool reading = digitalRead(BTN_BOOT);

  if (reading == LOW && lastBtnState == HIGH && (millis() - lastDebounceMs > 200)) {
    lastDebounceMs = millis();
    bootPressCount++;
    Serial.print("BOOT tusuna basildi! Sayac = ");
    Serial.println(bootPressCount);

    // Sadece alt sayac alanini guncelle (titreme olmadan)
    tft.fillRoundRect(8, 130, 112, 22, 4, COL_PANEL);
    tft.setTextColor(ST77XX_GREEN);
    tft.setTextSize(1);
    tft.setCursor(14, 137);
    tft.print("BOOT OK! : ");
    tft.print(bootPressCount);
  }

  lastBtnState = reading;
  delay(10);
}
