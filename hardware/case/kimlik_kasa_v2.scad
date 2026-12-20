// ============================================================================
// Dijital Kimlik Karti v2.1 — Egimli Yatay Masaustu Kasa (%100 Lehimsiz)
// ============================================================================
// Tasarim  : 12 derece arkaya egimli yatay masaustu govde + dikey 1.8" TFT
//            + yatay ESP-32S capraz yerlesim + tek parca yayli BOOT tusu
// Donanim  : Robotistan 24184 (Unvision 1.8" ST7735S, 55.0 x 34.5 mm, SD yok)
//            Robotistan 17720 (DOIT ESP-32S 30-Pin, 52.0 x 28.0 mm, Micro-USB)
// Yazici   : Bambu Lab P2S | 0.4 mm nozzle | PLA | 0.20 mm | 3 duvar | %15 Gyroid
// Destek   : GEREKMEZ (%0 destek — govde yuzustu, kapak sirtustu basilir)
// ============================================================================

$fn = 48;

// ---- Gorunum / Disa Aktarim Modu ----
// 0 = Baski (Govde + Kapak yan yana)
// 1 = Sadece Govde (govde_v2.stl)
// 2 = Sadece Arka Kapak (arka_kapak_v2.stl)
// 3 = 3 Dk Kizak + BOOT Test Parcasi (esp32_kizak_test.stl)
// 4 = Masada Kapali Montaj (gorsel kontrol)
// 5 = Kesit Gorunumu (ic bosluk, klips & BOOT pimi kontrolu)
mod_id = 4; // [0:Baski Cift, 1:Govde STL, 2:Kapak STL, 3:Kizak Test STL, 4:Montaj (Masada), 5:Kesit]

// ============================================================================
// 1. DOGRULANMIS DONANIM OLCULERI (Robotistan 24184 & 17720 + Cetvel) [mm]
// ============================================================================
// 1.8" ST7735S TFT (Dikey yerlesim: X = kisa kenar, Y = uzun kenar)
tft_pcb_w      = 34.5;   // TFT PCB genisligi (X)
tft_pcb_h      = 55.0;   // TFT PCB yuksekligi (Y)
tft_cam_kalin  = 2.3;    // LCD caminin PCB'den one cikintisi
tft_pcb_kalin  = 1.6;    // PCB kalinligi

// Gorunur ekran penceresi (Aktif alan 28.0x35.0 mm, siyah cerceve ~31x38 mm)
ekran_w        = 29.4;   // On pencere genisligi (X) — beyaz plastik cerceveyi gizler
ekran_h        = 36.8;   // On pencere yuksekligi (Y)
ekran_y_offset = 1.6;    // Cam penceresinin PCB merkezinden yukari (+) kaymasi (8-pin altta)

// ESP-32S 30-Pin DOIT DevKit V1 (Yatay yerlesim: X = uzun kenar, Y = kisa kenar)
esp_pcb_l      = 52.0;   // ESP-32S uzunlugu (X)
esp_pcb_w      = 28.0;   // ESP-32S genisligi (Y) — GERCEK OLCU 28.0 mm
esp_pcb_kalin  = 1.6;    // PCB kalinligi
esp_ust_yuk    = 3.3;    // RF kalkani / Micro-USB yuksekligi (arka kapaga bakan yuz)

// Dahili BOOT butonu konumu (DOIT 30-Pin, ekran sana bakarken USB SAGDA iken!)
// Montajda:
//   - On yuz (+Y'ye bakar): -X = SAG (USB tarafi), +X = SOL
//   - Arka kapak (rotate [0,180,0] ile kapanir): Kapak +X = Govde -X (SAG/USB)!
//   - Arkadan kapaga bakarken USB SOLDA kalir; ESP-32S bilesen yuzu arkaya
//     baktigi icin EN ustte (+Y), BOOT ise ALTTA (-Y) konumlanir!
boot_from_usb  = 5.2;    // BOOT buton merkezinin USB kenarindan iceri mesafesi
boot_from_mid  = 7.0;    // BOOT buton merkezinin PCB orta ekseninden asagi (-Y) mesafesi
boot_yuk_fark  = 1.1;    // RF kalkani ile BOOT buton tepesi arasi bosluk (basma pimi)

// ============================================================================
// 2. TOLERANSLAR (0.4 mm nozzle / Bambu P2S PLA icin ayrik parametreler) [mm]
// ============================================================================
tol_kapak      = 0.35;   // Arka kapak - govde gecme (snap-fit) tek yan boslugu
tol_esp_xy     = 0.95;   // ESP-32S kizak XY boslugu (+1.0 mm genisletildi -> 29.9 mm net kanal!)
tol_tft_xy     = 0.35;   // TFT yuva XY boslugu
tol_yay_yarik  = 1.30;   // Esneyen BOOT yay dili etrafindaki kesik genisligi

// ============================================================================
// 3. KASA GEOMETRISI VE ESTETIK PARAMETRELER [mm]
// ============================================================================
egim_aci       = 12.0;   // Masada arkaya bakis acisi (derece)
duvar_x        = 2.6;    // Sol/sag dis duvar kalinligi
duvar_y        = 3.4;    // Ust/alt dis duvar kalinligi (arka 0 deg dik dudak yuvasi icin guvenli et)
on_yuz_et      = 2.0;    // On cerceve kalinligi
arka_kapak_et  = 2.2;    // Arka kapak taban kalinligi
ic_derinlik    = 29.5;   // Capraz Dupont soket + bukulme payi dahil ic derinlik
kose_r         = 4.5;    // Dis kose yuvarlatma

// Kapak snap-fit dudak & klips ayarlari (arka yuva %100 dik 0 derece -> sifir surtme!)
dudak_yuk      = 5.0;    // Gecme dudagi yuksekligi
dudak_et       = 1.5;    // Dudak et kalinligi
klips_boy      = 14.0;   // Esneyen klips dili uzunlugu
klips_yarik    = 1.5;    // Klips esneme yarigi
tirnak_r       = 0.50;   // Kilit tirnagi cikintisi

// USB kablo kanali (Ekran sana bakarken SAG yan duvardan masaya paralel cikar)
usb_w          = 13.5;   // USB soket yuva genisligi (Y ekseni)
usb_h          = 9.5;    // USB soket yuva derinligi (Z ekseni)

// ---- TURETILEN OLCULER ----
ic_w           = 68.0;   // Yatay masaustu genisligi (ic)
ic_h           = 61.0;   // Dikey TFT 55 + alt/ust pay (ic)
dis_w          = ic_w + 2 * duvar_x;       // 73.2 mm
dis_h          = ic_h + 2 * duvar_y;       // 67.8 mm
on_toplam_z    = on_yuz_et + ic_derinlik;  // 31.5 mm
kayma_y        = on_toplam_z * tan(egim_aci); // ~6.70 mm

// Arka kapak dudak yuvasi (son 5.5 mm'de %100 dik 0 derece!)
yuva_w         = ic_w;
yuva_h         = ic_h - 1.6; // Egimli ust/alt duvardan 1.6 mm iceride -> duvar asla incelmez!
dudak_w        = yuva_w - 2 * tol_kapak;
dudak_h        = yuva_h - 2 * tol_kapak;
dudak_ic_w     = dudak_w - 2 * dudak_et;

// ESP-32S arka kapak merkezi (USB kapagin +X kenarinda -> montajda govdenin -X / SAG kenari!)
esp_kizak_w    = esp_pcb_w + 2 * tol_esp_xy; // 28.6 mm
esp_kizak_l    = esp_pcb_l + 2 * tol_esp_xy; // 52.6 mm
esp_cx         = +(dudak_ic_w / 2) - (esp_kizak_l / 2) - 0.8; // USB (+X) kapak duvarina dayali
esp_cy         = 0.0;

// ---- YARDIMCI MODULLER ----
module yuvarlak_kutu_2d(w, h, r) {
    offset(r = r)
        square([w - 2 * r, h - 2 * r], center = true);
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
// PARCA 1: ON GOVDE (govde_v2.stl — On ekran yuzu Z=0'da, %0 destek!)
// ============================================================================
module on_govde_v2() {
    ic_r = max(1.8, kose_r - duvar_x);

    union() {
        difference() {
            // 12 derece egimli dis govde
            egimli_kutu(dis_w, dis_h, on_toplam_z, kose_r, egim_aci);

            // Ana ic bosluk (on yuzden arka dudak yuvasina kadar)
            translate([0, -on_yuz_et * tan(egim_aci), on_yuz_et])
                egimli_kutu(ic_w, ic_h - 1.8, ic_derinlik - dudak_yuk + 0.6, ic_r, egim_aci);

            // Arka kapak icin %100 DIK (0 derece) gecme yuvasi (son dudak_yuk + 0.8 mm)
            // Kapak sifir surtunme ile dumduz Z ekseninde oturur!
            translate([0, -kayma_y, on_toplam_z - dudak_yuk - 0.6])
                yuvarlak_kutu(yuva_w, yuva_h, dudak_yuk + 1.4, ic_r);

            // On gorunur ekran penceresi
            translate([0, ekran_y_offset, -0.5])
                yuvarlak_kutu(ekran_w, ekran_h, on_yuz_et + 1.0, 1.2);

            // SAG yan duvarda masaya paralel Micro-USB kanali (-X duvarinda = ekran sana bakarken SAG!)
            translate([-dis_w / 2, -kayma_y + esp_cy, on_toplam_z - usb_h / 2 + 0.5])
                cube([duvar_x * 4, usb_w, usb_h + 1.5], center = true);

            // Ust yuzde 3'lu ince havalandirma yariklari (konseptteki gibi)
            for (i = [-1 : 1]) {
                z_slot = on_toplam_z * 0.44 + i * 4.2;
                y_top  = dis_h / 2 - z_slot * tan(egim_aci);
                translate([0, y_top, z_slot])
                    rotate([90 - egim_aci, 0, 0])
                        yuvarlak_kutu(34.0, 1.8, duvar_y * 4, 0.8);
            }

            // Snap-fit ic kilit oluklari (dik yuvanin UST ve ALT duvarlarinda)
            for (sy = [-1, 1]) {
                translate([0, -kayma_y + sy * (yuva_h / 2), on_toplam_z - dudak_yuk + 1.9])
                    rotate([0, 90, 0])
                        cylinder(h = klips_boy + 1.4, r = tirnak_r + 0.14, center = true);
            }

            // Ekran sana bakarken SOL (+X) arka kenarda tirnakla kapak acma centigi (pry notch)
            translate([dis_w / 2, -kayma_y, on_toplam_z])
                rotate([90, 0, 0])
                    cylinder(h = 12.0, r = 1.6, center = true);
        }

        // ---- DIKEY TFT TUTUCU RAYLAR + KOSE DESTEK BASAMAKLARI ----
        tft_ray_h  = 5.8;
        tft_ray_et = 2.0;
        for (sx = [-1, 1]) {
            translate([sx * (tft_pcb_w / 2 + tol_tft_xy + tft_ray_et / 2), 0, on_yuz_et + tft_ray_h / 2 - 0.2])
                cube([tft_ray_et, tft_pcb_h - 8.0, tft_ray_h + 0.4], center = true);
        }
        // Ust stoper
        translate([0, tft_pcb_h / 2 + tol_tft_xy + tft_ray_et / 2, on_yuz_et + tft_ray_h / 2 - 0.2])
            cube([tft_pcb_w * 0.65, tft_ray_et, tft_ray_h + 0.4], center = true);
        // Alt stoperler (8-pin header boslugu birakilir)
        for (sx = [-1, 1]) {
            translate([sx * (tft_pcb_w / 2 - 3.2), -(tft_pcb_h / 2 + tol_tft_xy + tft_ray_et / 2), on_yuz_et + tft_ray_h / 2 - 0.2])
                cube([5.5, tft_ray_et, tft_ray_h + 0.4], center = true);
        }
        // 4 kose PCB destek basamagi (2.3 mm — cam ezilmesin diye)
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
// ORTAK MODUL: ESP-32S KIRILMAZ SURGULU CEPLI KIZAK + YAYLI BOOT PIMI
// (Ince kirilan dikey kanca YOK! Anten ucu kalin cebe surulur, USB ucu
//  kalin kose yuvalarina oturur — %0 destek, 100 kere tak-cikar kirilmaz!)
// ============================================================================
module esp32_kizak_eklenti(taban_z) {
    z_alt     = esp_ust_yuk;               // 3.3 mm (PCB alt yuzu / RF kalkani seviyesi)
    pcb_yuva  = esp_pcb_kalin + 0.65;      // 2.25 mm (1.6 mm PCB sifir zorlamayla kayar)
    z_ust     = z_alt + pcb_yuva;          // 5.35 mm (ust tavan dudagi baslangici)
    tavan_et  = 2.2;                       // Kalin, kirilmaz ust tavan dudagi
    dayama_t  = 3.2;                       // USB karsisindaki (-X) sert dayama duvari
    yan_et    = 2.4;                       // Kalin yan duvarlar
    cep_derin = 4.2;                       // Anten ucunun cebe giren derinligi (pinlere degmez!)
    usb_kose  = 5.5;                       // USB tarafi ciplak kose uzunlugu

    // 1. ANTEN UCUNDA (-X) KIRILMAZ SURGULU CEP + SERT DAYAMA DUVARI
    //    Kart 15 deg aciyla anten ucundan bu cebe 4 mm girer -> asla kalkmaz, geri kacmaz!
    // Arka sert dayama duvari (-X)
    translate([esp_cx - esp_kizak_l / 2 - dayama_t / 2, esp_cy, taban_z + (z_ust + tavan_et) / 2 - 0.2])
        cube([dayama_t, esp_kizak_w + 2 * yan_et, z_ust + tavan_et + 0.4], center = true);

    // Anten ucu ust tavan dudagi (45 deg alt pahli -> %0 destek! PCB'yi ustten 4.2 mm kavrar)
    translate([esp_cx - esp_kizak_l / 2, esp_cy, taban_z])
        rotate([90, 0, 0])
            linear_extrude(height = esp_kizak_w + 2 * yan_et, center = true)
                polygon(points = [
                    [-dayama_t,  z_ust - 1.2],
                    [ 0.0,       z_ust],            // 45 deg baslangic (desteksiz!)
                    [ cep_derin, z_ust],            // PCB ustunu 4.2 mm kavrar
                    [ cep_derin, z_ust + tavan_et],
                    [-dayama_t,  z_ust + tavan_et]
                ]);

    // Anten ucu sag/sol kalin kose duvarlari + alt oturma basamaklari
    for (sy = [-1, 1]) {
        // Kalin yan duvar (anten kosesi)
        translate([
            esp_cx - esp_kizak_l / 2 + cep_derin / 2,
            esp_cy + sy * (esp_kizak_w / 2 + yan_et / 2),
            taban_z + (z_ust + tavan_et) / 2 - 0.2
        ])
            cube([cep_derin + 1.0, yan_et, z_ust + tavan_et + 0.4], center = true);

        // Anten kosesi alt destek basamagi (3.3 mm)
        translate([
            esp_cx - esp_kizak_l / 2 + cep_derin / 2,
            esp_cy + sy * (esp_kizak_w / 2 - 1.5),
            taban_z + z_alt / 2 - 0.2
        ])
            cube([cep_derin, 2.8, z_alt + 0.4], center = true);
    }

    // 2. USB UCUNDA (+X) KALIN KOSE TUTUCU DUVARLARI + HAFIF SURTUNME NOKTASI
    //    (Pinler orta ~40 mm'de %100 ACIK ve SERBEST! Ince kirilan kanca YOK!)
    for (sy = [-1, 1]) {
        x_usb = esp_cx + esp_kizak_l / 2 - usb_kose / 2;

        // Kalin, kirilmaz yan kose duvari (2.4 mm et)
        translate([
            x_usb,
            esp_cy + sy * (esp_kizak_w / 2 + yan_et / 2),
            taban_z + (z_ust + 1.4) / 2 - 0.2
        ])
            cube([usb_kose, yan_et, z_ust + 1.8], center = true);

        // Kucuk, yumusak 0.35 mm tutma boncugu (karti tatlica tutar, kirilmaz)
        translate([
            x_usb,
            esp_cy + sy * (esp_kizak_w / 2 + 0.05),
            taban_z + z_ust + 0.35
        ])
            rotate([0, 90, 0])
                cylinder(h = usb_kose - 1.0, r = 0.40, center = true);

        // USB kosesi alt destek basamagi (3.3 mm, BOOT yay dilinden tamamen ayrik!)
        translate([
            esp_cx + esp_kizak_l / 2 - 2.2,
            esp_cy + sy * (esp_kizak_w / 2 - 1.2),
            taban_z + z_alt / 2 - 0.2
        ])
            cube([4.0, 2.2, z_alt + 0.4], center = true);
    }

    // 3. Tek parca YAYLI BOOT TUSU ic basma pimi (plunger)
    //    USB kenari +X tarafinda -> USB sagda iken BOOT tusu ALTTA (-Y) yer alir!
    boot_x = (esp_cx + esp_kizak_l / 2) - boot_from_usb;
    boot_y = esp_cy - boot_from_mid;
    translate([boot_x, boot_y, taban_z + boot_yuk_fark / 2 - 0.2])
        cylinder(h = boot_yuk_fark + 0.4, d = 3.2, center = true);
}

// Arka kapak tabanini TAM BOYDAN BOYA kesen U-seklindeki yayli BOOT dili yarigi
module boot_yay_kesigi(taban_z) {
    boot_x = (esp_cx + esp_kizak_l / 2) - boot_from_usb;
    boot_y = esp_cy - boot_from_mid;
    dil_w  = 5.8;   // Parmak basma genisligi (Y) — kose basamagina asla degmez!
    dil_l  = 13.5;  // Yay kolu uzunlugu (X, mentese -X tarafinda!)
    yw     = tol_yay_yarik;

    // 3 kenarli "U" yarigi — Z=taban_z/2 merkezli, tabani %100 delip gecer!
    for (sy = [-1, 1]) {
        translate([boot_x - dil_l / 2 + 2.8, boot_y + sy * (dil_w / 2 + yw / 2), taban_z / 2])
            cube([dil_l, yw, taban_z + 2.0], center = true);
    }
    // Sag (+X, USB tarafi) dikey birlestirme yarigi
    translate([boot_x + 2.8 + yw / 2, boot_y, taban_z / 2])
        cube([yw, dil_w + 2 * yw, taban_z + 2.0], center = true);
}

// ============================================================================
// PARCA 2: ARKA KAPAK (arka_kapak_v2.stl — Sirtustu Z=0'da, %0 destek!)
// ============================================================================
module arka_kapak_v2() {
    dudak_r = max(1.4, kose_r - duvar_x - tol_kapak);

    union() {
        difference() {
            union() {
                // Dis kapak tabani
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
                        translate([dudak_w / 2, esp_cy, dudak_yuk / 2 + 0.2])
                            cube([dudak_et * 4, usb_w + 1.0, dudak_yuk + 2.0], center = true);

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
                    translate([0, sy * (dudak_h / 2), arka_kapak_et + dudak_yuk - 1.9])
                        rotate([0, 90, 0])
                            cylinder(h = klips_boy - 1.0, r = tirnak_r, center = true);
                }
            }

            // Tek parca yayli BOOT tusu "U" kesigi (tam delip gecer!)
            boot_yay_kesigi(arka_kapak_et);

            // Kapak acma centigi karsiligi (-X kenari, montajda onden SOL kenarda)
            translate([-dis_w / 2, 0, arka_kapak_et])
                rotate([90, 0, 0])
                    cylinder(h = 12.0, r = 1.4, center = true);

            // Arka kapakta sade ust havalandirma yariklari (Z=-0.5'ten tam delip gecer)
            for (i = [-1 : 1]) {
                translate([esp_cx - 4.0, +esp_kizak_w / 2 + 5.5 + i * 3.4, -0.5])
                    yuvarlak_kutu(26.0, 1.5, arka_kapak_et + 1.5, 0.7);
            }
        }

        // ESP-32S kizak + sert dayama + esneyen citcit + BOOT basma pimi
        esp32_kizak_eklenti(arka_kapak_et);
    }
}

// ============================================================================
// PARCA 3: 3 DAKIKALIK KIZAK + BOOT YAY TUSU TEST PARCASI (esp32_kizak_test.stl)
// ============================================================================
module esp32_kizak_test() {
    test_w = esp_kizak_l + 10.0; // ~62.6 mm
    test_h = esp_kizak_w + 10.0; // ~38.6 mm
    test_cx = esp_cx - 1.5;

    union() {
        difference() {
            // Ince test tabani (arka kapakla birebir ayni 2.2 mm kalinlik!)
            translate([test_cx, esp_cy, 0])
                yuvarlak_kutu(test_w, test_h, arka_kapak_et, 3.0);

            // Birebir ayni yayli BOOT tusu kesigi
            boot_yay_kesigi(arka_kapak_et);
        }

        // Birebir ayni ESP-32S kizagi + dayama + esneyen citcit + BOOT pimi
        esp32_kizak_eklenti(arka_kapak_et);
    }
}

// ============================================================================
// SAHNE / STL SECIMI
// ============================================================================
if (mod_id == 0) {
    translate([-(dis_w / 2 + 5.0), 0, 0])
        on_govde_v2();
    translate([+(dis_w / 2 + 5.0), 0, 0])
        arka_kapak_v2();
} else if (mod_id == 1) {
    on_govde_v2();
} else if (mod_id == 2) {
    arka_kapak_v2();
} else if (mod_id == 3) {
    translate([-(esp_cx - 1.5), 0, 0])
        esp32_kizak_test();
} else if (mod_id == 4) {
    // Masada 12 derece geriye yasli durus gorunumu
    rotate([90 - egim_aci, 0, 0]) {
        color("#2B2D31") on_govde_v2();
        color("#3F4248")
            translate([0, -kayma_y, on_toplam_z + arka_kapak_et])
                rotate([0, 180, 0])
                    arka_kapak_v2();
    }
} else if (mod_id == 5) {
    // Ortadan kesit (TFT yuva, dik arka kapak yuvasi & klips kontrolu)
    difference() {
        union() {
            color("#2B2D31") on_govde_v2();
            color("#5865F2")
                translate([0, -kayma_y, on_toplam_z + arka_kapak_et])
                    rotate([0, 180, 0])
                        arka_kapak_v2();
        }
        translate([0, -dis_h / 2 - 5, on_toplam_z / 2])
            cube([dis_w * 1.5, dis_h, on_toplam_z * 2.5], center = true);
    }
}
