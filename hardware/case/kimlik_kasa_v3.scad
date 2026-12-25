// ============================================================================
// Dijital Kimlik Karti v3.0 — 15° Egimli Masaustu Kasa + Fused ESP32_Box_v10
// ============================================================================
// Tasarim  : Mevcut 15° egimli dikdortgen masaustu tasarım dilimizi %100 korur;
//            MakerWorld'deki kanitlanmis ESP32_Box_v10'un (petek + BOOT/EN
//            yayli tuslar + 4 kose pimi + yan raylar) birebir 3D mesh'ini
//            arka kapaga TEK PARCA olarak fuzyonlar!
//            Acik pin yarikli kilit kapagi (object_2) de ayni baski tablasinda
//            0.000 mm degisiklikle yaninda cikar -> adamın tum olculeri %100 korunur!
// Donanim  : - Robotistan 24184 (Unvision 1.8" ST7735S, 55.0 x 34.5 mm, SD yok)
//            - Robotistan 17720 (DOIT ESP-32S 30-Pin, 52.0 x 28.0 mm, Micro-USB)
// Yazici   : Bambu Lab P2S | 0.4 mm nozzle | PLA | 0.20 mm | 3 duvar | %15 Gyroid
// Destek   : GEREKMEZ (%0 destek — 3 parcanin tamami Z=0'da duz basilir!)
// ============================================================================

$fn = 48;

// ---- Gorunum / Disa Aktarim Modu ----
// 0 = Tek Tabla Baski (Govde + Entegre Arka Kapak + Acik Pin Kilidi -> kimlik_kasa_v3_tek_tabla.stl)
// 1 = Sadece On Govde (govde_v3.stl)
// 2 = Sadece Entegre Arka Kapak (arka_kapak_v3_fused.stl — ESP32_Box_v10 kapagi gomulu!)
// 3 = Sadece Acik Pin Kilit Kapagi (esp32_pin_kapak_v3.stl — ESP32_Box_v10 birebir!)
// 4 = Masada 15° Kapali Montaj (tum 3 parca birlesik gorsel kontrol)
// 5 = Ortadan Kesit Gorunumu (TFT + Dupont odasi + entegre ESP32_Box_v10 kontrolu)
mod_id = 4; // [0:Tek Tabla, 1:Govde, 2:Entegre Kapak, 3:Pin Kapak, 4:Montaj 15deg, 5:Kesit]

// ============================================================================
// 1. DOGRULANMIS DONANIM & ESP32_Box_v10 OLCULERI [mm]
// ============================================================================
// 1.8" ST7735S TFT (Dikey yerlesim: X = kisa kenar, Y = uzun kenar)
tft_pcb_w      = 34.5;   // TFT PCB genisligi (X)
tft_pcb_h      = 55.0;   // TFT PCB yuksekligi (Y)
tft_cam_kalin  = 2.3;    // LCD caminin PCB'den one cikintisi
tft_pcb_kalin  = 1.6;    // PCB kalinligi

// Gorunur ekran penceresi (v2.1'e gore +2.2 mm yukari & ferah -> ust yazi kesilmez!)
ekran_w        = 30.0;   // On pencere genisligi (X)
ekran_h        = 38.4;   // On pencere yuksekligi (Y)
ekran_y_offset = 2.3;    // Cam penceresinin PCB merkezinden yukari (+) kaymasi (8-pin altta)

// Birebir import edilen ESP32_Box_v10 dis olculeri (dokunulmaz!)
box_l          = 55.8;   // Kapsul uzunlugu (X ekseni — yatay)
box_w          = 33.2;   // Kapsul genisligi (Y ekseni — dikey)
box_r          = 3.5;    // Kapsul dis kose radyusu
box_closed_h   = 11.5;   // Kapali toplam yukseklik (object_1 + object_2)

// ============================================================================
// 2. TOLERANSLAR (0.4 mm nozzle / Bambu P2S PLA) [mm]
// ============================================================================
tol_kapak      = 0.35;   // Arka kapak - on govde snap-fit gecme boslugu
tol_tft_xy     = 0.35;   // TFT yuva XY boslugu

// ============================================================================
// 3. KASA GEOMETRISI VE TASARIM DILIMIZ [mm]
// ============================================================================
egim_aci       = 15.0;   // Masada arkaya bakis acisi (derece)
duvar_x        = 2.6;    // Sol/sag dis duvar kalinligi
duvar_y        = 3.4;    // Ust/alt dis duvar kalinligi
on_yuz_et      = 2.0;    // On cerceve kalinligi
arka_kapak_et  = 2.0;    // ESP32_Box_v10'un 2.0 mm dis plakasiyla BIREBIR esit (sifir basamak!)
ic_derinlik    = 34.0;   // TFT(3.9) + Dupont odasi(~20.5) + ESP32_Box_v10(9.5 ic) = ferah!
kose_r         = 4.5;    // Dis kose yuvarlatma

// Kapak snap-fit dudak & klips ayarlari (arka yuva %100 dik 0 derece -> sifir surtme!)
dudak_yuk      = 5.4;    // Gecme dudagi yuksekligi
dudak_et       = 1.5;    // Dudak et kalinligi
klips_boy      = 16.0;   // Esneyen klips dili uzunlugu
klips_yarik    = 1.5;    // Klips esneme yarigi
tirnak_r       = 0.50;   // Kilit tirnagi cikintisi

// USB kablo kanali (Ekran sana bakarken SAG yan duvardan masaya paralel cikar)
usb_w          = 15.0;   // Genis Micro-USB fis acikligi (Y)
usb_h          = 12.5;   // Arka acik kenardan one dogru USB kanal derinligi (Z)

// ---- TURETILEN OLCULER ----
ic_w           = 68.4;   // Yatay masaustu ic genisligi
ic_h           = 61.6;   // Dikey TFT 55 + alt/ust pay
dis_w          = ic_w + 2 * duvar_x;          // 73.6 mm
dis_h          = ic_h + 2 * duvar_y;          // 68.4 mm
on_toplam_z    = on_yuz_et + ic_derinlik;     // 36.0 mm
kayma_y        = on_toplam_z * tan(egim_aci); // ~9.65 mm

// Arka kapak dudak yuvasi (son 5.5 mm'de %100 dik 0 derece!)
yuva_w         = ic_w;
yuva_h         = ic_h - 2.0;
dudak_w        = yuva_w - 2 * tol_kapak;      // 67.7 mm
dudak_h        = yuva_h - 2 * tol_kapak;      // 58.9 mm
dudak_ic_w     = dudak_w - 2 * dudak_et;      // 64.7 mm

// Fused ESP32_Box_v10 konumu (arka kapak koordinatlarinda!)
// Kapak kapatilirken rotate([0,180,0]) doner -> Kapak +X = Govde -X (SAG/USB)!
// +X kenarinda 0.8 mm bosluk -> object_2 pin kapagi dudaga hic degmeden rahatca oturur!
lid_cx         = +(dudak_ic_w / 2) - (box_l / 2) - 0.8; // +3.65 mm
lid_cy         = 0.0;

// ---- YARDIMCI MODULLER ----
module yuvarlak_kutu_2d(w, h, r) {
    r_safe = min(r, min(w, h) / 2 - 0.05);
    offset(r = r_safe)
        square([w - 2 * r_safe, h - 2 * r_safe], center = true);
}

module yuvarlak_kutu(w, h, z, r) {
    linear_extrude(height = z)
        yuvarlak_kutu_2d(w, h, r);
}

module egimli_kutu(w, h, z, r, egim) {
    dy = z * tan(egim);
    hull() {
        linear_extrude(height = 0.05)
            yuvarlak_kutu_2d(w, h, r);
        translate([0, -dy, z - 0.05])
            linear_extrude(height = 0.05)
                yuvarlak_kutu_2d(w, h, r);
    }
}

// ============================================================================
// PARCA 1: ON GOVDE (govde_v3.stl — On ekran yuzu Z=0'da, %0 destek!)
// ============================================================================
module on_govde_v3() {
    ic_r = max(1.8, kose_r - duvar_x);

    union() {
        difference() {
            // 15 derece egimli dis govde (bizim imza tasarim dilimiz)
            egimli_kutu(dis_w, dis_h, on_toplam_z, kose_r, egim_aci);

            // Ana ic bosluk
            translate([0, -on_yuz_et * tan(egim_aci), on_yuz_et])
                egimli_kutu(ic_w, ic_h - 2.0, ic_derinlik - dudak_yuk + 0.6, ic_r, egim_aci);

            // Arka kapak icin %100 DIK (0 derece) gecme yuvasi
            translate([0, -kayma_y, on_toplam_z - dudak_yuk - 0.6])
                yuvarlak_kutu(yuva_w, yuva_h, dudak_yuk + 1.6, ic_r);

            // On gorunur ekran penceresi + 45 deg estetik on pah
            translate([0, ekran_y_offset, -0.5])
                yuvarlak_kutu(ekran_w, ekran_h, on_yuz_et + 1.0, 1.2);
            hull() {
                translate([0, ekran_y_offset, -0.05])
                    yuvarlak_kutu(ekran_w + 1.4, ekran_h + 1.4, 0.05, 1.5);
                translate([0, ekran_y_offset, 0.85])
                    yuvarlak_kutu(ekran_w, ekran_h, 0.05, 1.2);
            }

            // SAG yan duvarda masaya paralel Micro-USB kanali (-X duvari = ekran sana bakarken SAG!)
            translate([-dis_w / 2, -kayma_y + lid_cy, on_toplam_z - usb_h / 2 + 0.6])
                cube([duvar_x * 4.5, usb_w, usb_h + 1.4], center = true);

            // Ust yuzde 3'lu ince havalandirma yariklari
            for (i = [-1 : 1]) {
                z_slot = on_toplam_z * 0.44 + i * 4.4;
                y_top  = dis_h / 2 - z_slot * tan(egim_aci);
                translate([0, y_top, z_slot])
                    rotate([90 - egim_aci, 0, 0])
                        yuvarlak_kutu(36.0, 1.8, duvar_y * 4, 0.8);
            }

            // Snap-fit ic kilit oluklari (dik yuvanin UST ve ALT duvarlarinda)
            for (sy = [-1, 1]) {
                translate([0, -kayma_y + sy * (yuva_h / 2), on_toplam_z - dudak_yuk + 2.0])
                    rotate([0, 90, 0])
                        cylinder(h = klips_boy + 1.6, r = tirnak_r + 0.14, center = true);
            }

            // Ekran sana bakarken SOL (+X) arka kenarda tirnakla kapak acma centigi
            translate([dis_w / 2, -kayma_y, on_toplam_z])
                rotate([90, 0, 0])
                    cylinder(h = 12.0, r = 1.6, center = true);
        }

        // ---- DIKEY TFT TUTUCU RAYLAR + 4 KOSE DESTEK BASAMAKLARI ----
        tft_ray_h  = 6.0;
        tft_ray_et = 2.0;
        for (sx = [-1, 1]) {
            translate([sx * (tft_pcb_w / 2 + tol_tft_xy + tft_ray_et / 2), 0, on_yuz_et + tft_ray_h / 2 - 0.2])
                cube([tft_ray_et, tft_pcb_h - 8.0, tft_ray_h + 0.4], center = true);
        }
        // Ust stoper
        translate([0, tft_pcb_h / 2 + tol_tft_xy + tft_ray_et / 2, on_yuz_et + tft_ray_h / 2 - 0.2])
            cube([tft_pcb_w * 0.65, tft_ray_et, tft_ray_h + 0.4], center = true);
        // Alt stoperler (8-pin header boslugu ortada acik)
        for (sx = [-1, 1]) {
            translate([sx * (tft_pcb_w / 2 - 3.2), -(tft_pcb_h / 2 + tol_tft_xy + tft_ray_et / 2), on_yuz_et + tft_ray_h / 2 - 0.2])
                cube([5.5, tft_ray_et, tft_ray_h + 0.4], center = true);
        }
        // 4 kose PCB destek basamagi (2.3 mm — LCD cami ezilmesin diye)
        st_sz = 3.4;
        for (sx = [-1, 1]) {
            for (sy = [-1, 1]) {
                translate([
                    sx * (tft_pcb_w / 2 - st_sz / 2 + 0.3),
                    sy * (tft_pcb_h / 2 - st_sz / 2 + 0.3),
                    on_yuz_et + tft_cam_kalin / 2 - 0.2
                ])
                    cube([st_sz, st_sz, tft_cam_kalin + 0.4], center = true);
            }
        }
    }
}

// ============================================================================
// PARCA 2: ENTEGRE ARKA KAPAK (arka_kapak_v3_fused.stl — Z=0'da duz, %0 destek!)
// - Bizim arka kapak + MakerWorld ESP32_Box_v10 kapagi (petek + BOOT/EN yayli
//   tuslar + 4 kose pimi + yan kilit raylari) TEK PARCA olarak fuzyonlandi!
// - Adamın hicbir olcusune dokunulmadi!
// ============================================================================
module arka_kapak_v3_fused() {
    dudak_r = max(1.4, kose_r - duvar_x - tol_kapak);

    union() {
        difference() {
            union() {
                // Dis kapak tabani (2.0 mm = ESP32_Box_v10 plakasiyla birebir esit!)
                yuvarlak_kutu(dis_w, dis_h, arka_kapak_et, kose_r);

                // %100 dik (0 derece) gecme dudagi + 45 deg giris pahi
                translate([0, 0, arka_kapak_et - 0.2])
                    difference() {
                        union() {
                            yuvarlak_kutu(dudak_w, dudak_h, dudak_yuk - 0.5, dudak_r);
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

                        // Sag (+X, montajda GOVDE -X / SAG!) kenarda USB kanali kesigi
                        translate([dudak_w / 2, lid_cy, dudak_yuk / 2 + 0.2])
                            cube([dudak_et * 4, usb_w + 1.5, dudak_yuk + 2.5], center = true);

                        // Ust ve alt (+Y / -Y) kenarlarda esneyen snap-fit klips yariklari
                        for (sy = [-1, 1]) {
                            for (sx = [-1, 1]) {
                                translate([sx * (klips_boy / 2 + klips_yarik / 2), sy * (dudak_h / 2), dudak_yuk / 2 + 0.5])
                                    cube([klips_yarik, dudak_et * 4, dudak_yuk + 0.4], center = true);
                            }
                        }
                    }

                // Ust ve alt esneyen klips tirnaklari
                for (sy = [-1, 1]) {
                    translate([0, sy * (dudak_h / 2), arka_kapak_et + dudak_yuk - 2.0])
                        rotate([0, 90, 0])
                            cylinder(h = klips_boy - 1.0, r = tirnak_r, center = true);
                }
            }

            // ESP32_Box_v10 kapaginin oturacagi temiz kesik (0.4 mm iceriden bindirmeli -> %100 tek parca kaynasir!)
            translate([lid_cx, lid_cy, -0.5])
                yuvarlak_kutu(box_l - 0.8, box_w - 0.8, arka_kapak_et + 1.5, box_r - 0.4);

            // Kapak acma centigi karsiligi (-X kenari, montajda onden SOL kenarda)
            translate([-dis_w / 2, 0, arka_kapak_et])
                rotate([90, 0, 0])
                    cylinder(h = 12.0, r = 1.4, center = true);
        }

        // BIREBIR ESP32_Box_v10 ust kapagi (petek + BOOT/EN yayli tuslar + 4 kose pimi + raylar)
        // Dis yuzu tam Z=0.00'da (arka kapakla sifira sifir!), USB +X tarafinda!
        translate([lid_cx, lid_cy, 3.2])
            rotate([0, 0, 90])
                rotate([180, 0, 0])
                    import("parts_v10/esp32_box_v10_lid.stl", convexity = 10);
    }
}

// ============================================================================
// PARCA 3: ACIK PIN YARIKLI KILIT KAPAGI (ESP32_Box_v10 object_2 + USB kose rahatlatma)
// - Dis olculer ve yan snap-fit raylar 0.000 mm degismeden korunur (arka kapakla %100 uyumlu!)
// - Sadece ic USB tarafinda (Y+) keskin 90 deg PCB koselerinin takildigi ic radus
//   ve on duvar +0.64 mm (toplam ic boy 52.45 mm) hassas rahatlatilir!
// ============================================================================
esp_usb_uzatma = 0.64; // On (USB) ic duvari +0.64 mm uzatma (51.81 -> 52.45 mm)

module esp32_pin_kapak_print() {
    // Baski yonu: Z=0'da tabani duz, %0 destek!
    rotate([0, 0, 90])
        difference() {
            translate([0, 0, 4.75])
                import("parts_v10/esp32_box_v10_base.stl", convexity = 10);

            // Sadece ic USB (+Y) tarafinda PCB taban seviyesinden (Z=3.60 mm) yukari hassas cep:
            // - X = 29.10 mm (yan snap raylarina hic dokunmaz!)
            // - Y = 22.00 .. (25.91 + esp_usb_uzatma) = 26.55 mm (on dis duvar 1.35 mm, kose >=1.10 mm saglam!)
            // - Kose radusu 0.45 mm -> keskin 90 deg ESP32 PCB koseleri surtmeden cuk oturur!
            translate([0, (22.00 + 25.91 + esp_usb_uzatma) / 2, 3.60])
                yuvarlak_kutu(29.10, (25.91 + esp_usb_uzatma) - 22.00, 6.50, 0.45);
        }
}

// ============================================================================
// SAHNE / STL SECIMI
// ============================================================================
if (mod_id == 0) {
    // TEK TABLADA TUM 3 PARCA (%0 destek!):
    // Sol = On Govde | Sag = Entegre Arka Kapak (petek+BOOT+EN) | Alt-Sag = Acik Pin Kilit Kapagi
    translate([-(dis_w / 2 + 5.0), 0, 0])
        on_govde_v3();
    translate([+(dis_w / 2 + 5.0), 0, 0])
        arka_kapak_v3_fused();
    translate([0, -(dis_h / 2 + box_w / 2 + 7.0), 0])
        esp32_pin_kapak_print();
} else if (mod_id == 1) {
    on_govde_v3();
} else if (mod_id == 2) {
    arka_kapak_v3_fused();
} else if (mod_id == 3) {
    esp32_pin_kapak_print();
} else if (mod_id == 4) {
    // Masada 15 derece geriye yasli tam montaj (tum 3 parca birlesik!)
    rotate([90 - egim_aci, 0, 0]) {
        color("#2B2D31") on_govde_v3();
        translate([0, -kayma_y, on_toplam_z + arka_kapak_et])
            rotate([0, 180, 0]) {
                color("#3F4248") arka_kapak_v3_fused();
                // Arka kapaktaki gomulu object_1'in ustune oturan object_2 (pin kapagi)
                color("#5865F2")
                    translate([lid_cx, lid_cy, box_closed_h - 4.75])
                        rotate([0, 0, 90])
                            rotate([180, 0, 0])
                                import("parts_v10/esp32_box_v10_base.stl", convexity = 10);
            }
    }
} else if (mod_id == 5) {
    // Ortadan kesit (TFT + Dupont odasi + gomulu ESP32_Box_v10 + pin kapagi kontrolu)
    difference() {
        union() {
            color("#2B2D31") on_govde_v3();
            translate([0, -kayma_y, on_toplam_z + arka_kapak_et])
                rotate([0, 180, 0]) {
                    color("#3F4248") arka_kapak_v3_fused();
                    color("#5865F2")
                        translate([lid_cx, lid_cy, box_closed_h - 4.75])
                            rotate([0, 0, 90])
                                rotate([180, 0, 0])
                                    import("parts_v10/esp32_box_v10_base.stl", convexity = 10);
                }
        }
        translate([0, -dis_h / 2 - 5, on_toplam_z / 2])
            cube([dis_w * 1.6, dis_h, on_toplam_z * 2.5], center = true);
    }
}
