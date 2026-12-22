#include <Wire.h>
#include <U8g2lib.h>
#include <Preferences.h>
#include <ChronosESP32.h>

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

// Pengaturan 4 Ekspresi: 0=Senang, 1=Marah, 2=Menangis, 3=Tidur
const int TOTAL_EKSPRESI = 4;
int gayaEkspresi = 0;
bool sedangDielus = false;
bool baruSajaKalibrasi = false;
unsigned long waktuMulaiSentuh = 0;
bool statusSentuhSebelumnya = LOW;

unsigned long waktuKedipTerakhir = 0;
bool sedangBerkedip = false;
unsigned long waktuGantiEkspresi = 0;

// Bitmap Logo Pembuka DS Persis Gambar (90 x 34 piksel)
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

  // 2. BACA SENSOR SENTUH (TAP = GANTI WAJAH, TAHAN = ELUS, TAHAN 3 DETIK = KALIBRASI)
  bool statusSentuh = digitalRead(PIN_SENTUH);

  if (statusSentuh == HIGH && statusSentuhSebelumnya == LOW) {
    waktuMulaiSentuh = sekarang;
    baruSajaKalibrasi = false;
  } 
  else if (statusSentuh == HIGH && statusSentuhSebelumnya == HIGH) {
    unsigned long durasiTahan = sekarang - waktuMulaiSentuh;

    if (durasiTahan >= 3000 && !baruSajaKalibrasi) {
      adcPenuh = (int)adcHalus;
      adcKosong = adcPenuh + 1690; 

      memori.putInt("penuh", adcPenuh);
      memori.putInt("kosong", adcKosong);

      baruSajaKalibrasi = true;
      sedangDielus = false;
      tampilkanNotifKalibrasi();
    } 
    else if (durasiTahan > 350 && !baruSajaKalibrasi) {
      sedangDielus = true;
    }
  } 
  else if (statusSentuh == LOW && statusSentuhSebelumnya == HIGH) {
    if (!sedangDielus && !baruSajaKalibrasi) {
      gayaEkspresi = (gayaEkspresi + 1) % TOTAL_EKSPRESI;
      waktuGantiEkspresi = sekarang;
    }
    sedangDielus = false;
  }
  statusSentuhSebelumnya = statusSentuh;

  // 3. GANTI EKSPRESI OTOMATIS SETIAP 5 DETIK (5000 ms)
  if (!sedangDielus && persenBensin > 15 && (sekarang - waktuGantiEkspresi >= 5000)) {
    gayaEkspresi = (gayaEkspresi + 1) % TOTAL_EKSPRESI;
    waktuGantiEkspresi = sekarang;
  }

  // 4. LOGIKA KEDIP MATA OTOMATIS
  if (!sedangDielus && persenBensin > 15) {
    if (!sedangBerkedip && (sekarang - waktuKedipTerakhir > 3200)) {
      sedangBerkedip = true;
      waktuKedipTerakhir = sekarang;
    } else if (sedangBerkedip && (sekarang - waktuKedipTerakhir > 160)) {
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
    gambarWajahMochiLucu(sekarang);
  }
  gambarBarBensinModern();
  u8g2.sendBuffer();
  
  delay(20);
}// 1. TAMPILAN NAVIGASI GOOGLE MAPS (LEBIH JELAS & MUDAH DIBACA)
void gambarNavigasiMaps(Navigation nav) {
  u8g2.drawRFrame(1, 1, 48, 48, 3);
  if (nav.hasIcon) {
    u8g2.drawBitmap(1, 1, 6, 48, nav.icon);
  } else {
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(13, 29, "MAPS");
  }

  // Angka jarak ke belokan berikutnya (huruf besar & tebal)
  String jarak = nav.distance.length() > 0 ? nav.distance : nav.title;
  if (jarak.length() <= 6) {
    u8g2.setFont(u8g2_font_helvB14_tr);
    u8g2.drawStr(53, 16, jarak.c_str());
  } else {
    u8g2.setFont(u8g2_font_helvB10_tr);
    u8g2.drawStr(53, 15, jarak.c_str());
  }

  u8g2.drawHLine(53, 19, 73);

  // Nama jalan / instruksi belokan (2 baris rapi)
  u8g2.setFont(u8g2_font_6x10_tr);
  String arah = nav.directions.length() > 0 ? nav.directions : "Ikuti rute";
  
  u8g2.drawStr(53, 30, arah.substring(0, 12).c_str());
  if (arah.length() > 12) {
    u8g2.drawStr(53, 40, arah.substring(12, 24).c_str());
  }

  // Waktu tiba (ETA)
  if (nav.eta.length() > 0) {
    u8g2.setFont(u8g2_font_5x8_tr);
    u8g2.drawStr(53, 49, ("Tiba " + nav.eta).c_str());
  }
}

// 2. ANIMASI OPENING LOGO DS
void animasiOpeningLogo() {
  for (int yPos = 64; yPos >= 11; yPos -= 4) {
    u8g2.clearBuffer();
    u8g2.drawXBMP(19, yPos, 90, 34, logo_ds_bits);
    u8g2.sendBuffer();
    delay(15);
  }

  for (int w = 0; w <= 90; w += 6) {
    u8g2.clearBuffer();
    u8g2.drawXBMP(19, 11, 90, 34, logo_ds_bits);
    u8g2.drawRFrame(19, 50, 90, 5, 2);
    u8g2.drawBox(20, 51, w > 88 ? 88 : w, 3);
    u8g2.sendBuffer();
    delay(25);
  }

  delay(800);

  for (int h = 0; h <= 32; h += 4) {
    u8g2.setDrawColor(0);
    u8g2.drawBox(0, 0, 128, h);
    u8g2.drawBox(0, 64 - h, 128, h);
    u8g2.setDrawColor(1);
    u8g2.sendBuffer();
    delay(20);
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

void gambarPipiImut(int gx, int gy) {
  u8g2.drawBox(14 + gx, 31 + gy, 6, 3);
  u8g2.drawBox(108 + gx, 31 + gy, 6, 3);
}

void gambarMulutKotakSenyum(int cx, int cy) {
  u8g2.drawBox(cx - 8, cy, 3, 3);
  u8g2.drawBox(cx - 5, cy + 3, 10, 3);
  u8g2.drawBox(cx + 5, cy, 3, 3);
}

// 3. WAJAH MOCHI MATA KOTAK (MELIRIK LAMBAT + 4 EKSPRESI)
void gambarWajahMochiLucu(unsigned long waktu) {
  int gerakNapasY = ((waktu / 450) % 2 == 0) ? 0 : -2;
  
  // Siklus melirik lambat: ganti posisi tiap 1.6 detik (1600 ms)
  int faseLirik = (waktu / 1600) % 4;
  int geserMataX = 0;
  int geserKilauX = 0;

  if (faseLirik == 1) {
    geserMataX = -6;  // Melirik ke kiri
    geserKilauX = -2;
  } else if (faseLirik == 3) {
    geserMataX = 6;   // Melirik ke kanan
    geserKilauX = 5;
  }

  // KONDISI 1: SEDANG DIELUS (> w <) + HATI PIXEL MELAYANG
  if (sedangDielus) {
    int getarX = (waktu / 65) % 2 == 0 ? -2 : 2;
    int hatiY = 10 - ((waktu / 140) % 7);

    u8g2.drawBox(24 + getarX, 15, 8, 4);
    u8g2.drawBox(32 + getarX, 19, 8, 4);
    u8g2.drawBox(24 + getarX, 23, 8, 4);

    u8g2.drawBox(96 + getarX, 15, 8, 4);
    u8g2.drawBox(88 + getarX, 19, 8, 4);
    u8g2.drawBox(96 + getarX, 23, 8, 4);

    gambarMulutKotakSenyum(64 + getarX, 32);
    gambarPipiImut(getarX, 1);

    u8g2.drawBox(60 + getarX, hatiY, 3, 3);
    u8g2.drawBox(65 + getarX, hatiY, 3, 3);
    u8g2.drawBox(59 + getarX, hatiY + 2, 10, 3);
    u8g2.drawBox(61 + getarX, hatiY + 5, 6, 2);
    u8g2.drawBox(63 + getarX, hatiY + 7, 2, 2);
    return;
  } 

  // KONDISI 2: BENSIN HABIS (<= 15%) -> WAJAH PUSING (X _ X) + DISPENSER SPBU
  if (persenBensin <= 15) {
    int goyangY = ((waktu / 280) % 2 == 0) ? 0 : 1;
    bool kedipAlert = ((waktu / 380) % 2 == 0);

    u8g2.drawLine(10, 13 + goyangY, 22, 25 + goyangY);
    u8g2.drawLine(22, 13 + goyangY, 10, 25 + goyangY);

    u8g2.drawLine(46, 13 + goyangY, 58, 25 + goyangY);
    u8g2.drawLine(58, 13 + goyangY, 46, 25 + goyangY);

    u8g2.drawBox(28, 31 + goyangY, 12, 3);

    if (kedipAlert) {
      u8g2.drawRBox(82, 7, 22, 29, 2);
      u8g2.setDrawColor(0);
      u8g2.drawBox(86, 11, 14, 8);
      u8g2.setDrawColor(1);
      u8g2.drawBox(80, 36, 26, 3);
      u8g2.drawLine(104, 14, 110, 14);
      u8g2.drawLine(110, 14, 110, 30);
      u8g2.drawLine(110, 30, 106, 33);
      u8g2.drawLine(106, 33, 106, 21);
    }

    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(6, 47, "ISI BENSIN!");
    return;
  }

  int gx = geserMataX;
  int gy = gerakNapasY;

  switch (gayaEkspresi) {
    case 0: // 1. SENANG (Mata Kotak Melirik Lambat)
      if (sedangBerkedip) {
        u8g2.drawBox(26 + gx, 20 + gy, 22, 4);
        u8g2.drawBox(80 + gx, 20 + gy, 22, 4);
      } else {
        u8g2.drawRBox(26 + gx, 12 + gy, 22, 18, 3);
        u8g2.drawRBox(80 + gx, 12 + gy, 22, 18, 3);
        u8g2.setDrawColor(0);
        u8g2.drawBox(32 + gx + geserKilauX, 15 + gy, 5, 5);
        u8g2.drawBox(86 + gx + geserKilauX, 15 + gy, 5, 5);
        u8g2.setDrawColor(1);
      }
      gambarMulutKotakSenyum(64 + (gx / 2), 33 + gy);
      gambarPipiImut(gx / 2, gy);
      break;

    case 1: // 2. MARAH (Mata Kotak Alis Tukik Melirik Lambat)
      {
        int getarMarah = ((waktu / 90) % 2 == 0) ? -1 : 1;
        int mx = gx + getarMarah;

        u8g2.drawRBox(26 + mx, 13 + gy, 22, 17, 2);
        u8g2.drawRBox(80 + mx, 13 + gy, 22, 17, 2);

        u8g2.setDrawColor(0);
        u8g2.drawTriangle(24 + mx, 11 + gy, 50 + mx, 11 + gy, 50 + mx, 21 + gy);
        u8g2.drawTriangle(78 + mx, 11 + gy, 104 + mx, 11 + gy, 78 + mx, 21 + gy);
        u8g2.setDrawColor(1);

        u8g2.drawBox(56 + (mx / 2), 37 + gy, 3, 3);
        u8g2.drawBox(59 + (mx / 2), 34 + gy, 10, 3);
        u8g2.drawBox(69 + (mx / 2), 37 + gy, 3, 3);

        if ((waktu / 280) % 2 == 0) {
          u8g2.drawBox(112, 6, 3, 3);
          u8g2.drawBox(118, 6, 3, 3);
          u8g2.drawBox(115, 9, 3, 3);
          u8g2.drawBox(112, 12, 3, 3);
          u8g2.drawBox(118, 12, 3, 3);
        }
      }
      break;

    case 2: // 3. MENANGIS (Mata Kotak Sedih Melirik Lambat + Air Mata Balok)
      {
        int isakY = ((waktu / 170) % 2 == 0) ? 0 : 1;
        int getarTangis = ((waktu / 100) % 2 == 0) ? -1 : 1;
        int tx = gx + getarTangis;
        int ty = gy + isakY;

        u8g2.drawRBox(26 + tx, 17 + ty, 22, 11, 2);
        u8g2.drawRBox(80 + tx, 17 + ty, 22, 11, 2);

        u8g2.drawLine(25 + tx, 14 + ty, 44 + tx, 10 + ty);
        u8g2.drawLine(103 + tx, 14 + ty, 84 + tx, 10 + ty);

        int geserAir = (waktu / 75) % 12;
        for (int y = 28 + geserAir; y <= 46; y += 6) {
          u8g2.drawBox(28 + tx, y, 3, 4);
          u8g2.drawBox(43 + tx, y + 2, 3, 4);
          u8g2.drawBox(82 + tx, y + 2, 3, 4);
          u8g2.drawBox(97 + tx, y, 3, 4);
        }

        u8g2.drawBox(57 + (tx / 2), 35 + ty, 14, 3);
        u8g2.drawBox(55 + (tx / 2), 38 + ty, 3, 3);
        u8g2.drawBox(70 + (tx / 2), 38 + ty, 3, 3);
      }
      break;

    case 3: // 4. TIDUR (Mata Kotak Terpejam Damai + Zzz Melayang)
      {
        int faseZ = (waktu / 550) % 3;

        u8g2.drawBox(26, 21 + gy, 22, 4);
        u8g2.drawBox(80, 21 + gy, 22, 4);

        int mulutS = ((waktu / 700) % 2 == 0) ? 5 : 3;
        u8g2.drawFrame(62, 33 + gy, mulutS, mulutS);
        gambarPipiImut(0, gy);

        u8g2.setFont(u8g2_font_5x8_tr);
        u8g2.drawStr(104, 18 - (faseZ * 2), "z");
        if (faseZ >= 1) {
          u8g2.setFont(u8g2_font_6x10_tr);
          u8g2.drawStr(111, 13 - (faseZ * 2), "Z");
        }
        if (faseZ >= 2) {
          u8g2.setFont(u8g2_font_6x12_tr);
          u8g2.drawStr(119, 9, "Z");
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