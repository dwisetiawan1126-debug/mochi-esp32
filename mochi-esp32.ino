#include <Wire.h>
#include <U8g2lib.h>
#include <Preferences.h>

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE, /* clock=*/ 9, /* data=*/ 8);
Preferences memori;

const int PIN_BENSIN = 0; // GPIO 0
const int PIN_SENTUH = 1; // GPIO 1

// Nilai default standar Honda Supra X 125
int adcPenuh  = 360;  
int adcKosong = 2050; 

float adcHalus = 1000;
int persenBensin = 80;

// Variabel Ekspresi & Animasi
const int TOTAL_EKSPRESI = 5;
int gayaEkspresi = 0;
bool sedangDielus = false;
bool baruSajaKalibrasi = false;
unsigned long waktuMulaiSentuh = 0;
bool statusSentuhSebelumnya = LOW;

unsigned long waktuKedipTerakhir = 0;
bool sedangBerkedip = false;
unsigned long waktuGantiEkspresi = 0;

// Bitmap Logo DS (90 x 34 piksel) untuk Opening Kontak ON (Panel 1)
const unsigned char logo_ds_bits[] U8X8_PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xFF, 0xFF, 0xFF, 0x3F, 0x00, 0xF0, 0xFF, 0xFF, 0xFF, 0x07, 0x00,
  0x00, 0xFE, 0xFF, 0xFF, 0x7F, 0x00, 0xF0, 0xFF, 0xFF, 0xFF, 0x0F, 0x00,
  0x00, 0xFC, 0xFF, 0xFF, 0xFF, 0x00, 0xF0, 0xFF, 0xFF, 0xFF, 0x1F, 0x00,
  0x00, 0xF8, 0xFF, 0xFF, 0xFF, 0x01, 0xF8, 0xFF, 0xFF, 0xFF, 0x3F, 0x00,
  0x00, 0xF0, 0xFF, 0xFF, 0xFF, 0x03, 0xF8, 0xFF, 0xFF, 0xFF, 0x7F, 0x00,
  0x00, 0xF0, 0xFF, 0xFF, 0xFF, 0x03, 0xF8, 0xFF, 0xFF, 0xFF, 0xFF, 0x00,
  0x00, 0xF8, 0xFF, 0xFF, 0xFF, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xF8, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xF8, 0x03, 0x00, 0xF8, 0x01, 0xF8, 0xFF, 0xFF, 0xFF, 0x07, 0x00,
  0x00, 0xFC, 0x03, 0x00, 0xF8, 0x01, 0xFC, 0xFF, 0xFF, 0xFF, 0x0F, 0x00,
  0x00, 0xFC, 0x01, 0x00, 0xFC, 0x00, 0xFC, 0xFF, 0xFF, 0xFF, 0x1F, 0x00,
  0x00, 0xFC, 0x01, 0x00, 0xFC, 0x00, 0xFC, 0xFF, 0xFF, 0xFF, 0x3F, 0x00,
  0x00, 0xFE, 0x01, 0x00, 0xFC, 0x00, 0xFE, 0xFF, 0xFF, 0xFF, 0x3F, 0x00,
  0x00, 0xFE, 0x00, 0x00, 0x7C, 0x00, 0xFE, 0xFF, 0xFF, 0xFF, 0x1F, 0x00,
  0x00, 0xFE, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x1F, 0x00,
  0x00, 0xFF, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00, 0xE0, 0x1F, 0x00,
  0x00, 0x7F, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00, 0xE0, 0x0F, 0x00,
  0x00, 0x7F, 0x00, 0x00, 0x3E, 0x00, 0x00, 0x00, 0x00, 0xE0, 0x0F, 0x00,
  0x80, 0x7F, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x0F, 0x00,
  0x80, 0x3F, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x07, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x07, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00, 0x00, 0xF8, 0x03, 0x00,
  0x00, 0x00, 0x00, 0x80, 0x1F, 0x00, 0x00, 0x00, 0x00, 0xF8, 0x03, 0x00,
  0x00, 0x00, 0x00, 0x80, 0x0F, 0x00, 0xFC, 0xFF, 0xFF, 0xFF, 0x03, 0x00,
  0xC0, 0xFF, 0xFF, 0xFF, 0x0F, 0x00, 0xFE, 0xFF, 0xFF, 0xFF, 0x01, 0x00,
  0xE0, 0xFF, 0xFF, 0xFF, 0x07, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00,
  0xF0, 0xFF, 0xFF, 0xFF, 0x03, 0x00, 0xFF, 0xFF, 0xFF, 0x7F, 0x00, 0x00,
  0xF8, 0xFF, 0xFF, 0xFF, 0x00, 0x80, 0xFF, 0xFF, 0xFF, 0x1F, 0x00, 0x00,
  0xFC, 0xFF, 0xFF, 0x7F, 0x00, 0xC0, 0xFF, 0xFF, 0xFF, 0x0F, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

void setup() {
  pinMode(PIN_SENTUH, INPUT);
  analogReadResolution(12);
  
  memori.begin("bensin-supra", false);
  adcPenuh  = memori.getInt("penuh", 360);
  adcKosong = memori.getInt("kosong", 2050);

  u8g2.begin();
  u8g2.setContrast(255);
  adcHalus = analogRead(PIN_BENSIN);

  animasiOpeningLogo();
  waktuGantiEkspresi = millis();
}

void loop() {
  unsigned long sekarang = millis();

  // 1. BACA & HALUSKAN SENSOR BENSIN
  int adcMentah = analogRead(PIN_BENSIN);
  adcHalus = (adcHalus * 0.95) + (adcMentah * 0.05);
  
  persenBensin = map((int)adcHalus, adcKosong, adcPenuh, 0, 100);
  persenBensin = constrain(persenBensin, 0, 100);

  // 2. BACA SENSOR SENTUH TTP223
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

  // 3. GANTI EKSPRESI OTOMATIS SETIAP 5.5 DETIK
  if (!sedangDielus && persenBensin > 15 && (sekarang - waktuGantiEkspresi > 5500)) {
    gayaEkspresi = (gayaEkspresi + 1) % TOTAL_EKSPRESI;
    waktuGantiEkspresi = sekarang;
  }

  // 4. LOGIKA KEDIP OTOMATIS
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
  u8g2.clearBuffer();
  gambarWajahImut(sekarang);
  gambarBarBensinTipis();
  u8g2.sendBuffer();
  
  delay(20);
}

// PANEL 1: ANIMASI OPENING LOGO DS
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
    u8g2.drawFrame(19, 50, 90, 4);
    u8g2.drawBox(19, 50, w, 4);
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

void gambarWajahImut(unsigned long waktu) {
  int gerakNapasY = ((waktu / 350) % 2 == 0) ? 0 : -2;
  int gerakTengokX = 0;
  
  int faseTengok = (waktu / 900) % 4;
  if (faseTengok == 1) gerakTengokX = -3;
  else if (faseTengok == 3) gerakTengokX = 3;

  // KONDISI SENTUH: REAKSI MANJA DIELUS (> w <)
  if (sedangDielus) {
    int getarX = (waktu / 55) % 2 == 0 ? -2 : 2;
    u8g2.setFont(u8g2_font_logisoso24_tr);
    u8g2.drawStr(24 + getarX, 32 - 2, ">");
    u8g2.drawStr(88 + getarX, 32 - 2, "<");

    u8g2.setFont(u8g2_font_helvB14_tr);
    u8g2.drawStr(57 + getarX, 38 - 2, "w");

    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(16 + getarX, 42 - 2, "///");
    u8g2.drawStr(94 + getarX, 42 - 2, "///");
    return;
  } 

  // KONDISI BENSIN HABIS (<= 15%): MENANGIS & AIR MATA JATUH
  if (persenBensin <= 15) {
    int isakY = ((waktu / 140) % 2 == 0) ? 0 : 1;
    int getarX = ((waktu / 90) % 2 == 0) ? -1 : 1;

    u8g2.drawLine(25 + getarX, 14 + isakY, 37 + getarX, 10 + isakY);
    u8g2.drawLine(103 + getarX, 14 + isakY, 91 + getarX, 10 + isakY);

    u8g2.setFont(u8g2_font_logisoso24_tr);
    u8g2.drawStr(25 + getarX, 33 + isakY, ">");
    u8g2.drawStr(87 + getarX, 33 + isakY, "<");

    int geserAirMata = (waktu / 70) % 14;
    for (int y = 29 + geserAirMata; y <= 48; y += 7) {
      u8g2.drawBox(29 + getarX, y, 2, 4);
      u8g2.drawBox(33 + getarX, y + 2, 2, 4);
      u8g2.drawBox(97 + getarX, y, 2, 4);
      u8g2.drawBox(93 + getarX, y + 2, 2, 4);
    }

    int tetesY = 30 + ((waktu / 55) % 18);
    u8g2.drawDisc(23 + getarX, tetesY, 2);
    u8g2.drawDisc(105 + getarX, tetesY, 2);

    int lebarMulut = ((waktu / 140) % 2 == 0) ? 7 : 5;
    u8g2.drawCircle(64 + getarX, 37 + isakY, lebarMulut, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    u8g2.drawHLine(64 - lebarMulut + getarX, 38 + isakY, lebarMulut * 2 + 1);
    return;
  }

  int gx = gerakTengokX;
  int gy = gerakNapasY;

  switch (gayaEkspresi) {
    case 0: // PANEL 2: HAPPY (^ w ^) - Mata Melengkung Tebal & Mulut 'w'
      if (sedangBerkedip) {
        u8g2.drawBox(26 + gx, 22 + gy, 22, 3);
        u8g2.drawBox(80 + gx, 22 + gy, 22, 3);
      } else {
        gambarMataMelengkungAtas(37 + gx, 26 + gy, 11);
        gambarMataMelengkungAtas(91 + gx, 26 + gy, 11);
      }
      // Mulut 'w' lembut
      u8g2.drawCircle(59 + gx, 33 + gy, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      u8g2.drawCircle(67 + gx, 33 + gy, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      break;

    case 1: // PANEL 3: CURIOSITY / LOOKING - Mata Bulat Melirik & Mulut 'D'
      {
        int lirik = ((waktu / 600) % 3) - 1;
        u8g2.drawDisc(38 + gx, 23 + gy, 10);
        u8g2.drawDisc(90 + gx, 23 + gy, 10);
        if (!sedangBerkedip) {
          u8g2.setDrawColor(0);
          u8g2.drawDisc(38 + gx + (lirik * 3), 23 + gy, 4);
          u8g2.drawDisc(90 + gx + (lirik * 3), 23 + gy, 4);
          u8g2.setDrawColor(1);
          u8g2.drawBox(34 + gx, 18 + gy, 2, 2);
          u8g2.drawBox(86 + gx, 18 + gy, 2, 2);
        } else {
          u8g2.setDrawColor(0);
          u8g2.drawBox(26 + gx, 12 + gy, 24, 18);
          u8g2.drawBox(78 + gx, 12 + gy, 24, 18);
          u8g2.setDrawColor(1);
        }
        // Mulut senyum terbuka 'D' (outline tebal)