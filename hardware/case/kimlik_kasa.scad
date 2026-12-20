// ============================================================================
// Dijital Kimlik Karti (ESP-32S + 1.8" ST7735 TFT) — Parametrik 3D Kasa v2
// ============================================================================
// Yazici   : Bambu Lab P2S | PLA | 0.20 mm katman | 3 duvar | %15 Gyroid
// Destek   : GEREKMEZ (On govde yuzustu, arka kapak sirtustu basilir)
//
// v2 Iyilesirmeleri:
//   - Esneyebilir snap-fit klips yariklari (kirilmadan acilip kapanir)
//   - Kapak acma tirnak centigi (pry notch)
//   - 45 derece giris pahi (kolay kapanma)
//   - Lehimsiz F-F jumper'lar icin guvenli ic derinlik (31 mm)
//   - TFT 6 mm raylar + 2.4 mm cam kose destek basamaklari (standoff)
//   - ESP-32S 6.5 mm raylar + dogru yonde (sagda) BOOT erisim penceresi
//
// ONEMLI: Baskidan once elindeki TFT ve ESP-32S kartlarini cetvel/kumpasla
// olcup asagidaki "KART OLCULERI" bolumunu dogrula!
// ============================================================================

$fn = 48;

// ---- Gorunum / Cikti Modu ----
mod_id = 0; // [0:Baski (STL), 1:Montaj, 2:Kesit]

// ---- 1. KART OLCULERI (Cetvel olcusune gore guncelle) [mm] ----
// 1.8" ST7735 TFT PCB olculeri (standart 8-pin modul)
tft_w          = 35.0;   // TFT PCB genisligi (X)
tft_h          = 56.0;   // TFT PCB yuksekligi (Y)
tft_cam_kalin  = 2.4;    // Ekran caminin PCB'den one cikintisi (kose destek yuksekligi)

// TFT aktif cam/ekran penceresi olculeri (PCB merkezine gore)
ekran_w        = 30.0;   // Gorunur cam genisligi (X)
ekran_h        = 37.5;   // Gorunur cam yuksekligi (Y)
ekran_y_offset = 2.0;    // Ekran caminin PCB merkezinden yukari (+) / asagi (-) kaymasi

// ESP-32S (30 Pin) PCB olculeri
esp_w          = 28.5;   // ESP-32S PCB genisligi (X)
esp_h          = 52.0;   // ESP-32S PCB yuksekligi (Y)

// ---- 2. KASA VE ACILIR-KAPANIR SNAP-FIT PARAMETRELERI [mm] ----
duvar          = 2.2;    // Dis duvar kalinligi (3 duvar PLA)
on_yuz_kalin   = 1.8;    // On cerceve et kalinligi
arka_kapak_et  = 2.2;    // Arka kapak taban kalinligi
ic_derinlik    = 31.0;   // F-F jumper dik bukulme payi dahil guvenli ic bosluk
kose_r         = 4.0;    // Dis kose yuvarlatma yaricapi
tol            = 0.35;   // Gecme toleransi (Bambu P2S PLA icin)
dudak_yuk      = 5.2;    // Arka kapak gecme dudagi yuksekligi
dudak_et       = 1.5;    // Esneyebilir dudak kalinligi
klips_boy      = 14.0;   // Esneyen snap-fit klips dili uzunlugu
klips_yarik    = 1.6;    // Klipsin iki yanindaki esneme yarigi genisligi
tirnak_r       = 0.55;   // Snap-fit kilit tirnagi cikintisi

// ---- 3. ACIKLIKLAR (USB, BOOT, Acma Centigi, Opsiyonel Aski) [mm] ----
usb_w          = 14.5;   // Alttaki USB kablo kanali genisligi
usb_h          = 9.5;    // USB kanali yuksekligi
lanyard_aktif  = false;  // Ust aski kulakcigi (varsayilan KAPALI - sade govde)
lanyard_w      = 12.0;   // (lanyard_aktif=true ise) aski deligi genisligi
lanyard_h      = 4.0;    // (lanyard_aktif=true ise) aski deligi yuksekligi
lanyard_kulak  = 9.5;    // (lanyard_aktif=true ise) aski kulakcigi cikintisi

// Arka kapakta BOOT tusuna erisim penceresi
// (Kapak 180 derece donup kapaninca -X degeri disaridan bakista SAG tarafta kalir)
boot_pencere_w = 10.0;
boot_pencere_h = 10.0;
boot_x_offset  = -6.5;   // Disaridan bakista (USB altta) +6.5 mm SAGDA (BOOT tusu)
boot_y_offset  = -19.5;  // USB kenarina yakin

// ---- TURETILEN OLCULER ----
ic_w  = max(tft_w, esp_w) + 5.0;   // Ic genislik (yan bosluklarla)
ic_h  = max(tft_h, esp_h) + 6.0;   // Ic yukseklik (alt/ust pin bosluguyla)
dis_w = ic_w + 2 * duvar;
dis_h = ic_h + 2 * duvar;
on_toplam_z = on_yuz_kalin + ic_derinlik;

// ---- YARDIMCI MODULLER ----
module yuvarlak_kutu(w, h, z, r) {
    linear_extrude(height = z)
        offset(r = r)
            square([w - 2 * r, h - 2 * r], center = true);
}

// ============================================================================
// PARCA 1: ON GOVDE (Yuzustu Z=0'da, destek gerektirmez)
// ============================================================================
module on_govde() {
    union() {
        difference() {
            union() {
                // Ana govde blogu
                yuvarlak_kutu(dis_w, dis_h, on_toplam_z, kose_r);

                // Opsiyonel ust boyun ipi (lanyard) kulakcigi
                if (lanyard_aktif) {
                    translate([0, dis_h / 2 + lanyard_kulak / 2 - 2.0, 0])
                        yuvarlak_kutu(22.0, lanyard_kulak + 4.0, 4.2, 3.5);
                }
            }

            // Ic bosluk
            translate([0, 0, on_yuz_kalin])
                yuvarlak_kutu(ic_w, ic_h, ic_derinlik + 1.0, max(1.5, kose_r - duvar));

            // On ekran gorunur cam penceresi
            translate([0, ekran_y_offset, -0.5])
                yuvarlak_kutu(ekran_w, ekran_h, on_yuz_kalin + 1.0, 1.2);

            // Opsiyonel ust lanyard gecis deligi
            if (lanyard_aktif) {
                translate([0, dis_h / 2 + lanyard_kulak / 2 - 0.5, -0.5])
                    yuvarlak_kutu(lanyard_w, lanyard_h, 5.5, 1.8);
            }

            // Alt USB kablo kanali (arka kenara acik)
            translate([0, -dis_h / 2, on_toplam_z - usb_h / 2 + 0.5])
                cube([usb_w, duvar * 4, usb_h + 1.5], center = true);

            // Snap-fit ic kilit oluklari (sadece klips dili genisliginde, sag ve sol)
            for (sx = [-1, 1]) {
                translate([sx * (ic_w / 2), 0, on_toplam_z - dudak_yuk + 2.0])
                    rotate([90, 0, 0])
                        cylinder(h = klips_boy + 1.2, r = tirnak_r + 0.15, center = true);
            }

            // Ust arka kenarda tirnakla kapak acma centigi (pry notch)
            translate([0, dis_h / 2, on_toplam_z])
                rotate([0, 90, 0])
                    cylinder(h = 11.0, r = 1.6, center = true);
        }

        // ---- TFT TUTUCU RAYLAR (6.0 mm yukseklik, ic duvara tam birlesik) ----
        ray_h = 6.0;
        tft_bosluk = 0.35;
        yan_ray_et = (ic_w / 2) - (tft_w / 2 + tft_bosluk) + 0.4;
        for (sx = [-1, 1]) {
            translate([sx * (tft_w / 2 + tft_bosluk + yan_ray_et / 2), 0, on_yuz_kalin + ray_h / 2])
                cube([yan_ray_et, tft_h - 8.0, ray_h], center = true);
        }
        // Ust stoper (ic ust duvara birlesik)
        ust_ray_et = (ic_h / 2) - (tft_h / 2 + tft_bosluk) + 0.4;
        translate([0, tft_h / 2 + tft_bosluk + ust_ray_et / 2, on_yuz_kalin + ray_h / 2])
            cube([tft_w * 0.55, ust_ray_et, ray_h], center = true);
        // Alt stoper (pin basligina engel olmaz, iki kenarda)
        for (sx = [-1, 1]) {
            translate([sx * (tft_w / 2 - 4.0), -(tft_h / 2 + tft_bosluk + ust_ray_et / 2), on_yuz_kalin + ray_h / 2])
                cube([5.5, ust_ray_et, ray_h], center = true);
        }

        // ---- TFT PCB KOSE DESTEK BASAMAKLARI (Cam ezilmesin diye 2.4 mm, tabana 0.3 mm gomulu) ----
        st_w = 3.2;
        st_h = 3.2;
        for (sx = [-1, 1]) {
            for (sy = [-1, 1]) {
                translate([
                    sx * (tft_w / 2 - st_w / 2 + 0.2),
                    sy * (tft_h / 2 - st_h / 2 + 0.2),
                    on_yuz_kalin + tft_cam_kalin / 2 - 0.15
                ])
                    cube([st_w, st_h, tft_cam_kalin + 0.3], center = true);
            }
        }
    }
}

// ============================================================================
// PARCA 2: ARKA KAPAK (Sirtustu Z=0'da, destek gerektirmez)
// ============================================================================
module arka_kapak() {
    dudak_w = ic_w - 2 * tol;
    dudak_h = ic_h - 2 * tol;
    dudak_r = max(1.2, kose_r - duvar - tol);

    union() {
        difference() {
            union() {
                // Dis kapak tabani
                yuvarlak_kutu(dis_w, dis_h, arka_kapak_et, kose_r);

                // Ic gecme dudagi + ust ucunda 45 derece giris pahi (tabana 0.2 mm gomulu)
                translate([0, 0, arka_kapak_et - 0.2])
                    difference() {
                        union() {
                            // Alt duz govde
                            yuvarlak_kutu(dudak_w, dudak_h, dudak_yuk - 0.5, dudak_r);
                            // Ust 0.8 mm giris pahi (kolay takma)
                            hull() {
                                translate([0, 0, dudak_yuk - 0.65])
                                    yuvarlak_kutu(dudak_w, dudak_h, 0.1, dudak_r);
                                translate([0, 0, dudak_yuk + 0.15])
                                    yuvarlak_kutu(dudak_w - 1.2, dudak_h - 1.2, 0.05, max(0.8, dudak_r - 0.6));
                            }
                        }
                        // Dudak ic boslugu
                        translate([0, 0, -0.5])
                            yuvarlak_kutu(dudak_w - 2 * dudak_et, dudak_h - 2 * dudak_et, dudak_yuk + 1.2, max(0.8, dudak_r - dudak_et));

                        // Alt USB kanali icin dudakta kesik
                        translate([0, -dudak_h / 2, dudak_yuk / 2 + 0.2])
                            cube([usb_w + 1.0, dudak_et * 4, dudak_yuk + 2.0], center = true);

                        // Esneyebilir snap-fit klips yariklari (sag ve sol dilin iki yaninda)
                        for (sx = [-1, 1]) {
                            for (sy = [-1, 1]) {
                                translate([sx * (dudak_w / 2), sy * (klips_boy / 2 + klips_yarik / 2), dudak_yuk / 2 + 0.5])
                                    cube([dudak_et * 4, klips_yarik, dudak_yuk + 0.4], center = true);
                            }
                        }
                    }

                // Snap-fit kilit tirnaklari (sadece esneyen dillerin ustunde)
                for (sx = [-1, 1]) {
                    translate([sx * (dudak_w / 2), 0, arka_kapak_et + dudak_yuk - 2.0])
                        rotate([90, 0, 0])
                            cylinder(h = klips_boy - 1.0, r = tirnak_r, center = true);
                }
            }

            // Havalandirma yariklari (ust ve orta bolge)
            for (i = [-2 : 2]) {
                translate([0, 10 + i * 5.0, -0.5])
                    yuvarlak_kutu(ic_w * 0.52, 2.0, arka_kapak_et + 1.0, 0.9);
            }

            // Dahili BOOT tusuna erisim penceresi (kapak kapaninca USB'nin saginda)
            translate([boot_x_offset, boot_y_offset, -0.5])
                yuvarlak_kutu(boot_pencere_w, boot_pencere_h, arka_kapak_et + 1.0, 2.0);

            // Ust kenarda tirnakla kapak acma centiginin karsiligi
            translate([0, dis_h / 2, arka_kapak_et])
                rotate([0, 90, 0])
                    cylinder(h = 11.0, r = 1.4, center = true);
        }

        // ---- ESP-32S TUTUCU RAYLAR (6.5 mm yukseklik, tabana 0.3 mm gomulu) ----
        esp_ray_h  = 6.5;
        esp_ray_et = 1.8;
        esp_bosluk = 0.35;
        for (sx = [-1, 1]) {
            translate([sx * (esp_w / 2 + esp_bosluk + esp_ray_et / 2), 0, arka_kapak_et + esp_ray_h / 2 - 0.15])
                cube([esp_ray_et, esp_h - 10.0, esp_ray_h + 0.3], center = true);
        }
        // ESP ust stoper
        translate([0, esp_h / 2 + esp_bosluk + esp_ray_et / 2, arka_kapak_et + esp_ray_h / 2 - 0.15])
            cube([esp_w * 0.5, esp_ray_et, esp_ray_h + 0.3], center = true);
    }
}

// ============================================================================
// SAHNE SECIMI
// ============================================================================
if (mod_id == 0) {
    // Iki parca yan yana, baski tablasinda Z=0
    translate([-(dis_w / 2 + 4.5), 0, 0])
        on_govde();
    translate([+(dis_w / 2 + 4.5), 0, 0])
        arka_kapak();
} else if (mod_id == 1) {
    // Kapali kasa gorunumu
    color("#313338") on_govde();
    color("#5865F2")
        translate([0, 0, on_toplam_z + arka_kapak_et])
            rotate([0, 180, 0])
                arka_kapak();
} else if (mod_id == 2) {
    // Sag yariyi kesip ic yapiyi goster
    difference() {
        union() {
            color("#313338") on_govde();
            color("#5865F2")
                translate([0, 0, on_toplam_z + arka_kapak_et])
                    rotate([0, 180, 0])
                        arka_kapak();
        }
        translate([dis_w / 2, 0, on_toplam_z / 2])
            cube([dis_w, dis_h * 1.5, on_toplam_z * 2], center = true);
    }
}
