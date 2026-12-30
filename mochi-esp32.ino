#include <Wire.h>
#include <U8g2lib.h>
#include <Preferences.h>
#include <ChronosESP32.h>
#include <esp_bt.h> // Library kontrol daya Bluetooth

// Inisialisasi layar OLED 128x64 (SCL = GPIO 9, SDA = GPIO 8)
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE, /* clock=*/ 9, /* data=*/ 8);
Preferences memori;
ChronosESP32 watch("Mochi Display"); // Nama Bluetooth di HP

// Pengaturan Pin ESP32-C3 SuperMini
const int PIN_BENSIN = 0; // GPIO 0 (Sensor pelampung bensin)
const int PIN_SENTUH = 1; // GPIO 1 (Sensor sentuh TTP223)

// Nilai batas kalibrasi pelampung bensin
int adcPenuh  = 360;  
int adcKosong = 2050; 

float adcHalus = 1000;
int persenBensin = 80;

// Pengaturan 4 Ekspresi Otomatis: 0=Normal, 1=Penasaran, 2=Menangis, 3=Tidur
const int TOTAL_EKSPRESI = 4;
int gayaEkspresi = 0;

// Logika Elus Bergantian (Senang <-> Marah)
bool sedangDielus = false;
bool modeElusMarah = false; // false = Elus Senang, true = Elus Marah
bool baruSajaKalibrasi = false;
unsigned long waktuMulaiSentuh = 0;
bool statusSentuhSebelumnya = LOW;

unsigned long waktuKedipTerakhir = 0;
bool sedangBerkedip = false;
unsigned long waktuGantiEkspresi = 0;

// Bitmap Logo Pembuka DS (90 x 34 piksel)
const unsigned char logo_ds_bits[] U8X8_PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xFE, 0xFF, 0xFF, 0xFF, 0xE0, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00,
  0x00, 0xFC, 0xFF, 0xFF, 0xFF, 0xC1, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00,
  0x00, 0xF8, 0xFF, 0xFF, 0xFF, 0x83, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00,
  0x00, 0xF0, 0xFF, 0xFF, 0xFF, 0x87, 0xFF, 0xFF, 0xFF, 0xFF, 0x03, 0x00,
  0x00, 0xE0, 0xFF, 0xFF, 0xFF, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0x07, 0x00,
  0x00, 0xE0, 0xFF, 0xFF, 0xFF, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xE0, 0x1F, 0x00, 0xF8, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xE0, 0x0F, 0x00, 0xFC, 0x03, 0xFE, 0xFF, 0xFF, 0x3F, 0x00, 0x00,
  0x00, 0xF0, 0x0F, 0x00, 0xFC, 0x03, 0xFE, 0xFF, 0xFF, 0x3F, 0x00, 0x00,
  0x00, 0xF0, 0x0F, 0x00, 0xFC, 0x03, 0xFE, 0xFF, 0xFF, 0x3F, 0x00, 0x00,
  0x00, 0xF0, 0x0F, 0x00, 0xFE, 0x01, 0xFF, 0xFF, 0xFF, 0x3F, 0x00, 0x00,
  0x00, 0xF8, 0x07, 0x00, 0xFE, 0x01, 0xFF, 0xFF, 0xFF, 0x1F, 0x00, 0x00,
  0x00, 0xF8, 0x07, 0x00, 0xFE, 0x01, 0xFF, 0xFF, 0xFF, 0x1F, 0x00, 0x00,
  0x00, 0xF8, 0x07, 0x00, 0xFE, 0x01, 0x00, 0x00, 0xF0, 0x1F, 0x00, 0x00,
  0x00, 0xF8, 0x03, 0x00, 0xFF, 0x00, 0x00, 0x00, 0xF0, 0x1F, 0x00, 0x00,
  0x00, 0xFC, 0x03, 0x00, 0xFF, 0x00, 0x00, 0x00, 0xF0, 0x0F, 0x00, 0x00,
  0x00, 0xFC, 0x03, 0x00, 0xFF, 0x00, 0x00, 0x00, 0xF0, 0x0F, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x80, 0x7F, 0x00, 0x00, 0x00, 0xF8, 0x0F, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x80, 0x7F, 0xE0, 0xFF, 0xFF, 0xFF, 0x07, 0x00, 0x00,
  0x00, 0xFC, 0xFF, 0xFF, 0x7F, 0xE0, 0xFF, 0xFF, 0xFF, 0x07, 0x00, 0x00,
  0x00, 0xFE, 0xFF, 0xFF, 0x3F, 0xE0, 0xFF, 0xFF, 0xFF, 0x03, 0x00, 0x00,
  0x00, 0xFF, 0xFF, 0xFF, 0x1F, 0xF0, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x00,
  0x80, 0xFF, 0xFF, 0xFF, 0x0F, 0xF0, 0xFF, 0xFF, 0x7F, 0x00, 0x00, 0x00,
  0xC0, 0xFF, 0xFF, 0xFF, 0x07, 0xF0, 0xFF, 0xFF, 0x3F, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

void setup() {
  // === MODE ADEM & HEMAT DAYA ===
  setCpuFrequencyMhz(80); // Turunkan kecepatan CPU dari 160MHz ke 80MHz
  
  pinMode(PIN_SENTUH, INPUT);
  analogReadResolution(12);
  
  memori.begin("mochi-fuel", false);
  adcPenuh  = memori.getInt("penuh", 360);
  adcKosong = memori.getInt("kosong", 2050);

  u8g2.begin();
  u8g2.setContrast(255);
  adcHalus = analogRead(PIN_BENSIN);

  watch.begin();
  watch.setBattery(80);
  
  // Turunkan daya pancar sinyal Bluetooth agar chip lebih dingin
  esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_DEFAULT, ESP_PWR_LVL_N0);
  esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, ESP_PWR_LVL_N0);
  esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_SCAN, ESP_PWR_LVL_N0);

  animasiOpeningLogo();
  waktuGantiEkspresi = millis();
}

void loop() {
  watch.loop();
  unsigned long sekarang = millis();

  // 1. BACA & HALUSKAN SINYAL PELAMPUNG BENSIN
  int adcMentah = analogRead(PIN_BENSIN);
  adcHalus = (adcHalus * 0.95) + (adcMentah * 0.05);
  
  persenBensin = map((int)adcHalus, adcKosong, adcPenuh, 0, 100);
  persenBensin = constrain(persenBensin, 0, 100);

  // 2. BACA SENSOR SENTUH
  // - Tap singkat: Ganti ekspresi mata
  // - Tahan (Elus): Bergantian Senang -> Marah -> Senang -> Marah
  // - Tahan 3.5 detik: Kalibrasi bensin penuh
  bool statusSentuh = digitalRead(PIN_SENTUH);

  if (statusSentuh == HIGH && statusSentuhSebelumnya == LOW) {
    waktuMulaiSentuh = sekarang;
    baruSajaKalibrasi = false;
  } 
  else if (statusSentuh == HIGH && statusSentuhSebelumnya == HIGH) {
    unsigned long durasiTahan = sekarang - waktuMulaiSentuh;

    if (durasiTahan >= 3500 && !baruSajaKalibrasi) {
      adcPenuh = (int)adcHalus;
      adcKosong = adcPenuh + 1690; 

      memori.putInt("penuh", adcPenuh);
      memori.putInt("kosong", adcKosong);

      baruSajaKalibrasi = true;
      sedangDielus = false;
      tampilkanNotifKalibrasi();
    } 
    else if (durasiTahan > 300 && !baruSajaKalibrasi) {
      sedangDielus = true;
    }
  } 
  else if (statusSentuh == LOW && statusSentuhSebelumnya == HIGH) {
    if (sedangDielus && !baruSajaKalibrasi) {
      // Balikkan status elus untuk sentuhan berikutnya (Senang <-> Marah)
      modeElusMarah = !modeElusMarah;
    } 
    else if (!sedangDielus && !baruSajaKalibrasi) {
      gayaEkspresi = (gayaEkspresi + 1) % TOTAL_EKSPRESI;
      waktuGantiEkspresi = sekarang;
    }
    sedangDielus = false;
  }
  statusSentuhSebelumnya = statusSentuh;

  // 3. GANTI EKSPRESI OTOMATIS SETIAP 7 DETIK
  if (!sedangDielus && persenBensin > 15 && (sekarang - waktuGantiEkspresi >= 7000)) {
    gayaEkspresi = (gayaEkspresi + 1) % TOTAL_EKSPRESI;
    waktuGantiEkspresi = sekarang;
  }

  // 4. LOGIKA KEDIP MATA OTOMATIS
  if (!sedangDielus && persenBensin > 15) {
    if (!sedangBerkedip && (sekarang - waktuKedipTerakhir > 3000)) {
      sedangBerkedip = true;
      waktuKedipTerakhir = sekarang;
    } else if (sedangBerkedip && (sekarang - waktuKedipTerakhir > 150)) {
      sedangBerkedip = false;
      waktuKedipTerakhir = sekarang;
    }
  }

  // 5. TAMPILKAN KE LAYAR OLED
  Navigation nav = watch.getNavigation();

  u8g2.clearBuffer();
  if (nav.active && !sedangDielus) {
    gambarNavigasiMaps(nav);
  } else {
    gambarMataRobotRubell(sekarang);
  }
  gambarBarBensinModern();
  u8g2.sendBuffer();
  
  delay(20);
}
// 1. TAMPILAN NAVIGASI GOOGLE MAPS
void gambarNavigasiMaps(Navigation nav) {
  u8g2.drawRFrame(1, 1, 48, 48, 3);
  if (nav.hasIcon) {
    u8g2.drawBitmap(1, 1, 6, 48, nav.icon);
  } else {
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(13, 29, "MAPS");
  }

  String jarak = nav.distance.length() > 0 ? nav.distance : nav.title;
  if (jarak.length() <= 6) {
    u8g2.setFont(u8g2_font_helvB14_tr);
    u8g2.drawStr(53, 16, jarak.c_str());
  } else {
    u8g2.setFont(u8g2_font_helvB10_tr);
    u8g2.drawStr(53, 15, jarak.c_str());
  }

  u8g2.drawHLine(53, 19, 73);

  u8g2.setFont(u8g2_font_6x10_tr);
  String arah = nav.directions.length() > 0 ? nav.directions : "Ikuti rute";
  
  u8g2.drawStr(53, 30, arah.substring(0, 12).c_str());
  if (arah.length() > 12) {
    u8g2.drawStr(53, 40, arah.substring(12, 24).c_str());
  }

  if (nav.eta.length() > 0) {
    u8g2.setFont(u8g2_font_5x8_tr);
    u8g2.drawStr(53, 49, ("Tiba " + nav.eta).c_str());
  }
}

// 2. ANIMASI OPENING LOGO DS (DURASI LEBIH LAMA & HALUS)
void animasiOpeningLogo() {
  for (int yPos = 64; yPos >= 10; yPos -= 2) {
    u8g2.clearBuffer();
    u8g2.drawXBMP(19, yPos, 90, 34, logo_ds_bits);
    u8g2.sendBuffer();
    delay(25);
  }

  for (int w = 0; w <= 90; w += 3) {
    u8g2.clearBuffer();
    u8g2.drawXBMP(19, 10, 90, 34, logo_ds_bits);
    u8g2.drawRFrame(19, 50, 90, 5, 2);
    u8g2.drawBox(20, 51, w > 88 ? 88 : w, 3);
    u8g2.sendBuffer();
    delay(45);
  }

  // Tahan tampilan logo penuh selama 1.8 detik
  delay(1800);

  for (int h = 0; h <= 32; h += 2) {
    u8g2.setDrawColor(0);
    u8g2.drawBox(0, 0, 128, h);
    u8g2.drawBox(0, 64 - h, 128, h);
    u8g2.setDrawColor(1);
    u8g2.sendBuffer();
    delay(25);
  }
}

void tampilkanNotifKalibrasi() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(16, 28, "KALIBRASI FULL");
  u8g2.drawStr(28, 46, "BERHASIL!");
  u8g2.sendBuffer();
  delay(1500);
}

// 3. MATA ROBOT BESAR ALA RUBELL NAV + ELUS SENANG / MARAH
void gambarMataRobotRubell(unsigned long waktu) {
  int napasY = ((waktu / 500) % 2 == 0) ? 0 : -1;
  
  int faseLirik = (waktu / 1800) % 4;
  int lirikX = 0;
  if (faseLirik == 1) lirikX = -8;
  else if (faseLirik == 3) lirikX = 8;

  // KONDISI 1: SEDANG DIELUS (BERGANTIAN SENANG <-> MARAH)
  if (sedangDielus) {
    if (!modeElusMarah) {
      // --- ELUS 1: EKSPRESI SENANG (Mata Melengkung ^ ^ + Hati) ---
      int goyangY = ((waktu / 120) % 2 == 0) ? 0 : -2;
      int hatiY = 16 - ((waktu / 130) % 10);

      u8g2.drawRBox(18, 12 + goyangY, 34, 24, 11);
      u8g2.setDrawColor(0);
      u8g2.drawRBox(23, 21 + goyangY, 24, 18, 8);
      u8g2.setDrawColor(1);

      u8g2.drawRBox(76, 12 + goyangY, 34, 24, 11);
      u8g2.setDrawColor(0);
      u8g2.drawRBox(81, 21 + goyangY, 24, 18, 8);
      u8g2.setDrawColor(1);

      u8g2.drawBox(60, hatiY, 3, 3);
      u8g2.drawBox(65, hatiY, 3, 3);
      u8g2.drawBox(59, hatiY + 2, 10, 3);
      u8g2.drawBox(61, hatiY + 5, 6, 2);
      u8g2.drawBox(63, hatiY + 7, 2, 2);
    } else {
      // --- ELUS 2: EKSPRESI MARAH (Mata Menyipit Tajam + Simbol Kesal) ---
      int getarX = ((waktu / 65) % 2 == 0) ? -2 : 2;

      u8g2.drawRBox(18 + getarX, 11, 34, 28, 7);
      u8g2.drawRBox(76 + getarX, 11, 34, 28, 7);

      u8g2.setDrawColor(0);
      u8g2.drawTriangle(16 + getarX, 8, 54 + getarX, 8, 54 + getarX, 25);
      u8g2.drawTriangle(74 + getarX, 8, 112 + getarX, 8, 74 + getarX, 25);
      u8g2.setDrawColor(1);

      if ((waktu / 220) % 2 == 0) {
        u8g2.drawBox(114, 5, 3, 3);
        u8g2.drawBox(120, 5, 3, 3);
        u8g2.drawBox(117, 8, 3, 3);
        u8g2.drawBox(114, 11, 3, 3);
        u8g2.drawBox(120, 11, 3, 3);
      }
    }
    return;
  } 

  // KONDISI 2: BENSIN HABIS (<= 15%) -> MATA SILANG (X X) + DISPENSER SPBU
  if (persenBensin <= 15) {
    int goyangY = ((waktu / 280) % 2 == 0) ? 0 : 1;
    bool kedipAlert = ((waktu / 380) % 2 == 0);

    for (int i = -1; i <= 1; i++) {
      u8g2.drawLine(14 + i, 12 + goyangY, 32 + i, 30 + goyangY);
      u8g2.drawLine(32 + i, 12 + goyangY, 14 + i, 30 + goyangY);
      u8g2.drawLine(46 + i, 12 + goyangY, 64 + i, 30 + goyangY);
      u8g2.drawLine(64 + i, 12 + goyangY, 46 + i, 30 + goyangY);
    }

    if (kedipAlert) {
      u8g2.drawRBox(84, 7, 22, 29, 2);
      u8g2.setDrawColor(0);
      u8g2.drawBox(88, 11, 14, 8);
      u8g2.setDrawColor(1);
      u8g2.drawBox(82, 36, 26, 3);
      u8g2.drawLine(106, 14, 112, 14);
      u8g2.drawLine(112, 14, 112, 30);
      u8g2.drawLine(112, 30, 108, 33);
      u8g2.drawLine(108, 33, 108, 21);
    }

    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(8, 47, "ISI BENSIN!");
    return;
  }

  // KONDISI 3: 4 EKSPRESI MATA ROBOT RUBELL NAV
  int gx = lirikX;
  int gy = napasY;

  switch (gayaEkspresi) {
    case 0: // 1. MATA ROBOT NORMAL (Besar, Tebal, Sudut Bulat Halus)
      if (sedangBerkedip) {
        u8g2.drawRBox(18 + gx, 23 + gy, 34, 5, 2);
        u8g2.drawRBox(76 + gx, 23 + gy, 34, 5, 2);
      } else {
        u8g2.drawRBox(18 + gx, 9 + gy, 34, 32, 9);
        u8g2.drawRBox(76 + gx, 9 + gy, 34, 32, 9);
      }
      break;

    case 1: // 2. MATA PENASARAN / ASIMETRIS
      if (sedangBerkedip) {
        u8g2.drawRBox(18 + gx, 23 + gy, 34, 5, 2);
        u8g2.drawRBox(76 + gx, 23 + gy, 34, 5, 2);
      } else {
        u8g2.drawRBox(18 + gx, 7 + gy, 36, 35, 10);
        u8g2.drawRBox(78 + gx, 16 + gy, 32, 18, 6);
      }
      break;

    case 2: // 3. MATA MENANGIS / SEDIH
      {
        int isakY = ((waktu / 180) % 2 == 0) ? 0 : 1;
        u8g2.drawRBox(18 + gx, 13 + gy + isakY, 34, 24, 7);
        u8g2.drawRBox(76 + gx, 13 + gy + isakY, 34, 24, 7);

        u8g2.setDrawColor(0);
        u8g2.drawTriangle(16 + gx, 10 + gy, 42 + gx, 10 + gy, 16 + gx, 22 + gy);
        u8g2.drawTriangle(86 + gx, 10 + gy, 112 + gx, 10 + gy, 112 + gx, 22 + gy);
        u8g2.setDrawColor(1);

        int geserAir = (waktu / 80) % 10;
        u8g2.drawBox(22 + gx, 38 + geserAir, 4, 5);
        u8g2.drawBox(102 + gx, 38 + geserAir, 4, 5);
      }
      break;

    case 3: // 4. MATA TIDUR / SANTAI (Zzz)
      {
        int faseZ = (waktu / 550) % 3;
        u8g2.drawRBox(18, 22 + gy, 34, 6, 3);
        u8g2.drawRBox(76, 22 + gy, 34, 6, 3);

        u8g2.setFont(u8g2_font_5x8_tr);
        u8g2.drawStr(106, 17 - (faseZ * 2), "z");
        if (faseZ >= 1) {
          u8g2.setFont(u8g2_font_6x10_tr);
          u8g2.drawStr(113, 12 - (faseZ * 2), "Z");
        }
        if (faseZ >= 2) {
          u8g2.setFont(u8g2_font_6x12_tr);
          u8g2.drawStr(120, 8, "Z");
        }
      }
      break;
  }
}

// 4. BAR BENSIN 8 SEGMEN DIGITAL (HURUF E - F)
void gambarBarBensinModern() {
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawStr(2, 62, "E");
  u8g2.drawRFrame(12, 53, 84, 10, 2);

  int jumlahBalok = map(persenBensin, 0, 100, 0, 8);
  if (persenBensin > 0 && jumlahBalok == 0) jumlahBalok = 1;

  bool tampilkanIsi = true;
  if (persenBensin <= 15 && (millis() / 380) % 2 == 0) {
    tampilkanIsi = false;
  }

  if (tampilkanIsi) {
    for (int i = 0; i < jumlahBalok; i++) {
      int posX = 15 + (i * 10);
      u8g2.drawRBox(posX, 55, 8, 6, 1);
    }
  }

  u8g2.drawStr(100, 62, "F");

  u8g2.drawRBox(112, 53, 7, 9, 1);
  u8g2.setDrawColor(0);
  u8g2.drawBox(114, 55, 3, 3);
  u8g2.setDrawColor(1);
  u8g2.drawVLine(120, 55, 6);
  u8g2.drawPixel(119, 55);
}
