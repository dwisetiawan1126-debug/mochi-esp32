#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <Preferences.h>

// Inisialisasi OLED 128x64 I2C (SDA = GPIO 8, SCL = GPIO 9 untuk ESP32-C3 SuperMini)
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE, /* clock=*/ 9, /* data=*/ 8);
Preferences preferences;

// Definisi Pin
const int PIN_BENSIN = 0;   // GPIO 0 (ADC) untuk sensor pelampung bensin
const int PIN_SENTUH = 1;   // GPIO 1 untuk sensor sentuh TTP223

// Variabel Kalibrasi & Bensin
int nilaiAdcPenuh = 2800;   // Nilai default ADC saat tangki penuh (bisa dikalibrasi)
int nilaiAdcKosong = 400;   // Nilai default ADC saat tangki kosong
int persenBensin = 100;
float adcRataRata = 2800;

// Variabel Animasi & Sentuhan
int gayaEkspresi = 0;
const int TOTAL_EKSPRESI = 5;
unsigned long waktuGantiEkspresi = 0;
unsigned long waktuKedip = 0;
bool sedangBerkedip = false;

bool statusSentuhSebelumnya = false;
unsigned long waktuMulaiSentuh = 0;
bool sedangDielus = false;
bool sudahKalibrasiTahan = false;

// Variabel Animasi Air Mata (Bensin Tipis)
int posisiAirMataY = 0;

// Deklarasi Fungsi
void tampilkanLogoOpening();
void bacaSensorBensin();
void cekSensorSentuh(unsigned long waktuSekarang);
void gambarWajahImut(unsigned long waktu);
void gambarWajahMenangis(unsigned long waktu);
void gambarBarBensinTipis();
void gambarMataMelengkungAtas(int x, int y, int r);
void gambarMataMelengkungBawah(int x, int y, int r);

void setup() {
  pinMode(PIN_SENTUH, INPUT);
  analogReadResolution(12); // Resolusi ADC ESP32-C3 (0 - 4095)

  // Ambil data kalibrasi tersimpan
  preferences.begin("mochi-bensin", false);
  nilaiAdcPenuh = preferences.getInt("penuh", 2800);
  nilaiAdcKosong = preferences.getInt("kosong", 400);

  u8g2.begin();
  tampilkanLogoOpening();

  adcRataRata = analogRead(PIN_BENSIN);
  waktuGantiEkspresi = millis();
  waktuKedip = millis();
}

void loop() {
  unsigned long sekarang = millis();

  bacaSensorBensin();
  cekSensorSentuh(sekarang);

  // Atur ritme kedipan mata otomatis setiap 3 - 5 detik
  if (!sedangBerkedip && (sekarang - waktuKedip > 3500)) {
    sedangBerkedip = true;
    waktuKedip = sekarang;
  } else if (sedangBerkedip && (sekarang - waktuKedip > 150)) {
    sedangBerkedip = false;
    waktuKedip = sekarang;
  }

  // Ganti ekspresi otomatis tiap 7 detik jika tidak sedang dielus
  if (!sedangDielus && (sekarang - waktuGantiEkspresi > 7000)) {
    gayaEkspresi = (gayaEkspresi + 1) % TOTAL_EKSPRESI;
    waktuGantiEkspresi = sekarang;
  }

  u8g2.clearBuffer();

  // Jika bensin <= 15%, tampilkan wajah menangis
  if (persenBensin <= 15) {
    gambarWajahMenangis(sekarang);
  } else {
    gambarWajahImut(sekarang);
  }

  // Gambar indikator batang bensin di bagian paling bawah layar
  gambarBarBensinTipis();

  u8g2.sendBuffer();
  delay(30);
}

void tampilkanLogoOpening() {
  for (int i = 0; i <= 100; i += 5) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_logisoso24_tr);
    u8g2.drawStr(44, 36, "DS");

    // Bingkai loading bar
    u8g2.drawFrame(24, 46, 80, 8);
    int lebarBar = map(i, 0, 100, 0, 76);
    u8g2.drawBox(26, 48, lebarBar, 4);

    u8g2.sendBuffer();
    delay(35);
  }
  delay(300);
}

void bacaSensorBensin() {
  int bacaMentah = analogRead(PIN_BENSIN);
  // Filter halus agar jarum/bar tidak loncat-loncat saat motor goyang
  adcRataRata = (adcRataRata * 0.92) + (bacaMentah * 0.08);

  int persen = map((int)adcRataRata, nilaiAdcKosong, nilaiAdcPenuh, 0, 100);
  persenBensin = constrain(persen, 0, 100);
}

void cekSensorSentuh(unsigned long waktuSekarang) {
  bool disentuh = (digitalRead(PIN_SENTUH) == HIGH);

  if (disentuh && !statusSentuhSebelumnya) {
    waktuMulaiSentuh = waktuSekarang;
    sudahKalibrasiTahan = false;
  }

  if (disentuh) {
    unsigned long durasiTahan = waktuSekarang - waktuMulaiSentuh;

    // Jika ditahan > 3 detik, simpan nilai penuh tangki saat ini
    if (durasiTahan >= 3000 && !sudahKalibrasiTahan) {
      nilaiAdcPenuh = (int)adcRataRata;
      preferences.putInt("penuh", nilaiAdcPenuh);
      sudahKalibrasiTahan = true;

      // Tampilkan notifikasi singkat di layar
      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_ncenB08_tr);
      u8g2.drawStr(18, 35, "TANGKI PENUH OK!");
      u8g2.sendBuffer();
      delay(1000);
    } else if (durasiTahan > 300) {
      sedangDielus = true;
    }
  } else {
    // Saat jari dilepas setelah sentuhan singkat (tap), ganti ekspresi
    if (statusSentuhSebelumnya && !sedangDielus && !sudahKalibrasiTahan) {
      gayaEkspresi = (gayaEkspresi + 1) % TOTAL_EKSPRESI;
      waktuGantiEkspresi = waktuSekarang;
    }
    sedangDielus = false;
  }

  statusSentuhSebelumnya = disentuh;
}

void gambarWajahImut(unsigned long waktu) {
  int gerakTengokX = (int)(sin(waktu / 900.0) * 4);
  int gerakNapasY = (int)(cos(waktu / 600.0) * 2);

  // Jika sensor sentuh sedang ditahan (dielus), tampilkan wajah manja
  if (sedangDielus) {
    gambarMataMelengkungAtas(37, 26 + gerakNapasY, 11);
    gambarMataMelengkungAtas(91, 26 + gerakNapasY, 11);
    // Pipi merona
    u8g2.drawDisc(22, 34 + gerakNapasY, 4);
    u8g2.drawDisc(106, 34 + gerakNapasY, 4);
    // Mulut kucing 'w'
    u8g2.drawCircle(59, 34 + gerakNapasY, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
    u8g2.drawCircle(67, 34 + gerakNapasY, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
    return;
  }

  int gx = gerakTengokX;
  int gy = gerakNapasY;

  switch (gayaEkspresi) {
    case 0: // HAPPY (^ w ^)
      if (sedangBerkedip) {
        u8g2.drawBox(26 + gx, 22 + gy, 22, 3);
        u8g2.drawBox(80 + gx, 22 + gy, 22, 3);
      } else {
        gambarMataMelengkungAtas(37 + gx, 26 + gy, 11);
        gambarMataMelengkungAtas(91 + gx, 26 + gy, 11);
      }
      u8g2.drawCircle(59 + gx, 33 + gy, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      u8g2.drawCircle(67 + gx, 33 + gy, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      break;

    case 1: // CURIOSITY / MELIRIK
      {
        int lirik = ((waktu / 600) % 3) - 1;
        u8g2.drawDisc(38 + gx, 23 + gy, 10);
        u8g2.drawDisc(90 + gx, 23 + gy, 10);
        if (!sedangBerkedip) {
          u8g2.setDrawColor(0);
          u8g2.drawDisc(38 + gx + (lirik * 3), 23 + gy, 4);
          u8g2.drawDisc(90 + gx + (lirik * 3), 23 + gy, 4);
          u8g2.setDrawColor(1);
        }
        u8g2.drawDisc(64 + gx, 36 + gy, 4);
      }
      break;

    case 2: // COOL / SANTAI
      u8g2.drawBox(25 + gx, 18 + gy, 24, 6);
      u8g2.drawBox(79 + gx, 18 + gy, 24, 6);
      u8g2.drawLine(49 + gx, 20 + gy, 79 + gx, 20 + gy);
      u8g2.drawLine(58 + gx, 36 + gy, 70 + gx, 34 + gy);
      break;

    case 3: // EXCITED / BERBINAR
      u8g2.drawDisc(38 + gx, 23 + gy, 11);
      u8g2.drawDisc(90 + gx, 23 + gy, 11);
      u8g2.setDrawColor(0);
      u8g2.drawDisc(34 + gx, 19 + gy, 3);
      u8g2.drawDisc(86 + gx, 19 + gy, 3);
      u8g2.setDrawColor(1);
      u8g2.drawCircle(64 + gx, 33 + gy, 6, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      break;

    case 4: // SLEEPY / NGANTUK
      u8g2.drawBox(27 + gx, 25 + gy, 20, 3);
      u8g2.drawBox(81 + gx, 25 + gy, 20, 3);
      u8g2.drawCircle(64 + gx, 36 + gy, 3);
      break;
  }
}

void gambarWajahMenangis(unsigned long waktu) {
  int getarX = ((waktu / 80) % 2 == 0) ? -1 : 1;

  // Mata sedih melengkung ke bawah
  gambarMataMelengkungBawah(37 + getarX, 20, 10);
  gambarMataMelengkungBawah(91 + getarX, 20, 10);

  // Mulut gemetar sedih
  u8g2.drawCircle(64 + getarX, 40, 7, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);

  // Animasi tetesan air mata jatuh
  posisiAirMataY = (waktu / 40) % 24;
  u8g2.drawDisc(28 + getarX, 26 + posisiAirMataY, 2);
  u8g2.drawDisc(100 + getarX, 26 + ((posisiAirMataY + 12) % 24), 2);
}

void gambarBarBensinTipis() {
  // Jika bensin <= 15%, bar berkedip sebagai peringatan
  if (persenBensin <= 15 && ((millis() / 300) % 2 == 0)) {
    return;
  }

  // Bingkai bar bensin tipis di bawah layar (y = 57)
  u8g2.drawFrame(14, 57, 100, 6);
  int lebarIsi = map(persenBensin, 0, 100, 0, 96);
  if (lebarIsi > 0) {
    u8g2.drawBox(16, 59, lebarIsi, 2);
  }
}

void gambarMataMelengkungAtas(int x, int y, int r) {
  for (int i = 0; i < 3; i++) {
    u8g2.drawCircle(x, y + i, r, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
  }
}

void gambarMataMelengkungBawah(int x, int y, int r) {
  for (int i = 0; i < 3; i++) {
    u8g2.drawCircle(x, y + i, r, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  }
}
