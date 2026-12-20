# Kablolama Rehberi (8 Kablo SPI — Lehimsiz / Breadboard'suz)

Bu rehber, **ESP-32S (30 Pin)** ve **1.8" ST7735 TFT LCD (8 Pin SPI)** bağlantısını 8 adet **Dişi-Dişi (F-F) jumper kablo** ile güvenli ve hatasız şekilde yapman için hazırlandı.

---

## 0. Önce 3.3V Regülatör Kontrolü (Çok Önemli!)

TFT ekranını ters çevir, **kırmızı veya mavi PCB'nin arkasına** bak:
* **U1** yazan yerde 3 bacaklı küçük siyah bir çip (üzerinde genelde `662K`, `XC6206`, `AMS1117` veya `J3Y` benzeri voltaj regülatörü) **VARSA** → **Senaryo A** uygula (`VCC -> VIN`, `LED -> 3V3`).
* **U1** yeri boşsa veya sadece 0 ohm dirençle köprülenmişse (regülatör **YOKSA**) → **Senaryo B** uygula (`VCC -> 3V3`, `LED -> D21`).

> **Emin değilsen güvenli tercih:** **Senaryo B** (`VCC -> 3V3`, `LED -> D21`) çoğu 1.8" TFT'de ekranı yakma riski olmadan çalışır! (Regülatörlü kartlarda 3.3V ile görüntü çok soluk veya hiç gelmezse o zaman `VCC`'yi `VIN` (5V)'ye alırsın.)

---

## 1. Kısa Devre Yalıtımı (Kablolamadan Önce)

1.8" TFT ekranın arkasında parlak metal bir **SD kart yuvası** bulunur.
* İki kartı sırt sırta koymadan önce **metal SD kart yuvasının tamamını elektrik bandıyla** (en az 2 kat) kapla.
* ESP-32S'in altındaki lehim noktaları metal SD yuvaya asla temas etmemeli.

---

## 2. Kesin 8-Pin Bağlantı Tablosu

Kabloları takarken **ESP-32S'in USB kablosu BİLGİSAYARA TAKILI OLMASIN!**

| Sıra | 1.8" TFT Ekran Pini | ESP-32S (30 Pin) Pini | Görevi | Not |
| :---: | :--- | :--- | :--- | :--- |
| 1 | **GND** | **GND** | Toprak (0V) | Önce GND takmak iyi alışkanlıktır |
| 2 | **VCC** | **VIN** *(Senaryo A)* veya **3V3** *(Senaryo B)* | Besleme | Üstteki regülatör kontrolüne göre seç |
| 3 | **SCK** *(CLK)* | **D18** (`GPIO 18`) | SPI Clock | Donanımsal VSPI SCK |
| 4 | **SDA** *(MOSI)* | **D23** (`GPIO 23`) | SPI Data | Donanımsal VSPI MOSI |
| 5 | **RES** *(RESET / RST)* | **D4** (`GPIO 4`) | Donanımsal Reset | |
| 6 | **DC** *(A0 / RS)* | **D2** (`GPIO 2`) | Veri / Komut | Aşağıdaki flash notuna bak |
| 7 | **CS** | **D5** (`GPIO 5`) | Chip Select | Donanımsal VSPI CS |
| 8 | **BLK** *(LED / BL)* | **3V3** *(Senaryo A)* veya **D21** (`GPIO 21`) *(Senaryo B)* | Arka Işık | Firmware `GPIO 21`'i otomatik `HIGH` yapar |

> **Ekstra buton yok:** Sayfa geçişleri ve Wi-Fi ayar modu için ESP-32S üzerindeki dahili **`BOOT`** tuşu (`GPIO 0`) kullanılır.

---

## 3. Bilinen Donanım İpuçları

* **Kod yüklerken `Failed to connect to ESP32` hatası alırsan:**
  1. Arduino IDE `Connecting.....` yazarken ESP-32S üzerindeki **`BOOT`** tuşuna 1–2 saniye basılı tut, yükleme başlayınca bırak.
  2. Hâlâ bağlanmazsa sadece **`D2` (GPIO 2 / DC)** kablosunu geçici olarak çekip kodu yükle, yükleme bitince geri tak (`GPIO 2` ESP32'nin boot strapping pinidir).
* **USB kablosu seçimi:** Sadece şarj amaçlı (data hattı olmayan) kablolarla PC'de COM portu görünmez. Veri aktarım destekli bir Micro-USB / Type-C kablo kullan.
* **Güç kuralı (Faz 1):** Pil ve TP4056 bu fazda bağlanmayacak; güç yalnızca USB portundan verilecek.
