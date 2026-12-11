#include "bileklik_donanimi.h"

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <SPI.h>

#include <cstdio>
#include <cstring>

Adafruit_ST7789 ekran(&SPI, kEkranCs, kEkranDc, kEkranRst);
U8G2_FOR_ADAFRUIT_GFX yazi;

namespace {

Adafruit_NeoPixel ledler(kLedSayisi, kLedPini, NEO_GRB + NEO_KHZ800);
int ledDurumu = -1;  // yanan renk (Renk'in sayısı); -1 = sönük

// Her kutunun son çizilen hali: yeri, renkleri, yazısı.
char kutuOnceki[kKutuEnFazla][96] = {};

// Düğme
bool dugmeHam = false;     // son okunan
bool dugmeBasili = false;  // titreşimi geçmiş, kesin durum
uint32_t dugmeDegisimMs = 0;
uint32_t basisBasMs = 0;

const uint8_t* yaziTipi(int harf, bool kalin) {
  if (kalin) {
    if (harf >= 24) return u8g2_font_helvB24_te;
    if (harf >= 18) return u8g2_font_helvB18_te;
    if (harf >= 14) return u8g2_font_helvB14_te;
    if (harf >= 12) return u8g2_font_helvB12_te;
    return u8g2_font_helvB10_te;
  }
  if (harf >= 24) return u8g2_font_helvR24_te;
  if (harf >= 18) return u8g2_font_helvR18_te;
  if (harf >= 14) return u8g2_font_helvR14_te;
  if (harf >= 12) return u8g2_font_helvR12_te;
  return u8g2_font_helvR10_te;
}

// Bir küçük harf boyu; 10 en küçüğü.
int kucugu(int harf) {
  if (harf > 18) return 18;
  if (harf > 14) return 14;
  if (harf > 12) return 12;
  return 10;
}

uint32_t ledRengi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return Adafruit_NeoPixel::Color(255, 0, 0);
    case Renk::Sari: return Adafruit_NeoPixel::Color(255, 160, 0);
    case Renk::Yesil: return Adafruit_NeoPixel::Color(0, 255, 0);
    case Renk::Mor: return Adafruit_NeoPixel::Color(150, 0, 255);
    default: return Adafruit_NeoPixel::Color(255, 255, 255);  // belirsiz: beyaz
  }
}

// Bir satır yazı; taban: yazının taban çizgisinin y'si.
void satirCiz(Kutu k, const char* s, bool ortala, int taban) {
  int x = k.x + 4;
  if (ortala) x = k.x + (k.en - yazi.getUTF8Width(s)) / 2;
  yazi.drawUTF8(x, taban, s);
}

}  // namespace

void bileklikBaslat() {
  // LED'ler: açılışta veri ucundan geçen rastgele bitler yakmış olabilir, söndürülür.
  ledler.begin();
  ledler.setBrightness(40);  // 255'te 40: göz almaz, pil az harcanır
  ledler.clear();
  ledler.show();

  // Ekran. SPI'nin yalnız saat ve veri ucu kullanılır (ekrandan okunmaz).
  SPI.begin(kEkranSaat, -1, kEkranVeri, -1);
  ekran.init(kEkranEn, kEkranEn, SPI_MODE3);  // mod 3: CS ucu olmayan ekranlarda da çalışır
  ekran.setSPISpeed(40000000);  // 40 MHz (kütüphane 16 MHz'le başlar): çizim kısa sürsün
  yazi.begin(ekran);
  ekraniTemizle(ST77XX_BLACK);

  // Motor ekrandan sonra: SPI kurulurken pinine dokunulmasın.
  pinMode(kMotorPini, OUTPUT);
  digitalWrite(kMotorPini, LOW);
  pinMode(kDugmePini, INPUT_PULLUP);  // basınca LOW
}

void kutuYaz(int no, Kutu k, uint16_t zemin, uint16_t renk, int harf, bool kalin, bool ortala,
             const char* s) {
  if (no < 0 || no >= kKutuEnFazla) return;
  char yeni[sizeof kutuOnceki[0]];
  std::snprintf(yeni, sizeof yeni, "%d,%d,%d,%d,%u,%u,%d,%d,%d|%s", k.x, k.y, k.en, k.boy,
                zemin, renk, harf, kalin, ortala, s);
  if (std::strcmp(yeni, kutuOnceki[no]) == 0) return;  // değişmedi
  std::strcpy(kutuOnceki[no], yeni);

  ekran.fillRect(k.x, k.y, k.en, k.boy, zemin);
  // Sığana kadar küçült (en küçüğü 10 piksel).
  yazi.setFont(yaziTipi(harf, kalin));
  while (harf > 10 && yazi.getUTF8Width(s) > k.en - 8) {
    harf = kucugu(harf);
    yazi.setFont(yaziTipi(harf, kalin));
  }
  yazi.setForegroundColor(renk);
  // Kütüphane yazı tipi değişince harflerin zeminini de boyar: zemin kutunun rengi olmalı.
  yazi.setBackgroundColor(zemin);
  const int ust = yazi.getFontAscent();      // harflerin taban çizgisinden yukarısı
  const int alt = -yazi.getFontDescent();    // aşağısı (ç, ş, y'nin kuyruğu)

  if (yazi.getUTF8Width(s) <= k.en - 8) {  // tek satır: ortası kutunun ortasında
    satirCiz(k, s, ortala, k.y + (k.boy + ust - alt) / 2);
    return;
  }
  // En küçük harfle de sığmıyor: sığan son boşluktan iki satıra bölünür.
  char ilk[sizeof kutuOnceki[0]];
  int bol = -1;
  for (int i = 0; s[i] != '\0' && i < static_cast<int>(sizeof ilk) - 1; ++i) {
    if (s[i] != ' ') continue;
    std::memcpy(ilk, s, i);
    ilk[i] = '\0';
    if (yazi.getUTF8Width(ilk) > k.en - 8) break;
    bol = i;
  }
  if (bol < 0) {  // bölünecek boşluk yok: kenardan taşar
    satirCiz(k, s, ortala, k.y + (k.boy + ust - alt) / 2);
    return;
  }
  std::memcpy(ilk, s, bol);
  ilk[bol] = '\0';
  const int satir = ust + alt;
  const int taban = k.y + (k.boy - 2 * satir) / 2 + ust;
  satirCiz(k, ilk, ortala, taban);
  satirCiz(k, s + bol + 1, ortala, taban + satir);
}

void ekraniTemizle(uint16_t renk) {
  ekran.fillScreen(renk);
  for (int i = 0; i < kKutuEnFazla; ++i) kutuOnceki[i][0] = '\0';
}

uint16_t ekranRengi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return ST77XX_RED;
    case Renk::Sari: return ST77XX_YELLOW;
    case Renk::Yesil: return ST77XX_GREEN;
    case Renk::Mor: return 0x780F;  // mor
    default: return 0x8410;         // belirsiz: gri
  }
}

uint16_t zemindeYazi(Renk r) {
  if (r == Renk::Kirmizi || r == Renk::Mor) return ST77XX_WHITE;
  return ST77XX_BLACK;
}

const char* renkAdi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return "KIRMIZI";
    case Renk::Sari: return "SARI";
    case Renk::Yesil: return "YEŞİL";
    case Renk::Mor: return "MOR";
    default: return "BELİRSİZ";
  }
}

void ledleriYak(Renk r) {
  if (static_cast<int>(r) == ledDurumu) return;
  ledDurumu = static_cast<int>(r);
  ledler.fill(ledRengi(r));
  ledler.show();
}

void ledleriSondur() {
  if (ledDurumu == -1) return;
  ledDurumu = -1;
  ledler.clear();
  ledler.show();
}

void motor(bool acik) { digitalWrite(kMotorPini, acik ? HIGH : LOW); }

Basis dugmeBasisi(uint32_t simdiMs) {
  const bool ham = digitalRead(kDugmePini) == LOW;
  if (ham != dugmeHam) {  // değişti: 30 ms aynı kalırsa kabul edilir (kontak titreşimi)
    dugmeHam = ham;
    dugmeDegisimMs = simdiMs;
  }
  if (simdiMs - dugmeDegisimMs < 30 || ham == dugmeBasili) return Basis::Yok;
  dugmeBasili = ham;
  if (dugmeBasili) {  // basıldı: bırakılınca ne kadar basıldığına bakılır
    basisBasMs = simdiMs;
    return Basis::Yok;
  }
  if (simdiMs - basisBasMs >= 800) return Basis::Uzun;
  return Basis::Kisa;
}

int pilYuzdesi() {
  const int miliVolt = analogReadMilliVolts(kPilPini) * 2;  // bölücü gerilimi yarıya indirir
  int yuzde = (miliVolt - 3300) * 100 / (4200 - 3300);
  if (yuzde < 0) yuzde = 0;
  if (yuzde > 100) yuzde = 100;
  return yuzde;
}
