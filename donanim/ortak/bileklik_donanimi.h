// İki bilekliğin (kazazede ve personel) ortak parçaları: ekran, LED şerit, titreşim motoru,
// düğme ve pil. Bağlantılar donanim/README.md'de.

#pragma once

#include <Adafruit_ST7789.h>
#include <U8g2_for_Adafruit_GFX.h>

#include <cstdint>

#include "triyaj.h"  // Renk

// XIAO ESP32S3 pinleri (GPIO numaraları; README'deki tablo).
constexpr int kPilPini = 1;     // D0
constexpr int kEkranDc = 2;     // D1
constexpr int kEkranCs = 3;     // D2
constexpr int kEkranRst = 4;    // D3
constexpr int kSda = 5;         // D4
constexpr int kScl = 6;         // D5
constexpr int kLedPini = 43;    // D6
constexpr int kDugmePini = 44;  // D7
constexpr int kEkranSaat = 7;   // D8
constexpr int kMotorPini = 8;   // D9
constexpr int kEkranVeri = 9;   // D10
constexpr int kLedSayisi = 8;

constexpr int kEkranEn = 240;  // piksel; ekran kare

extern Adafruit_ST7789 ekran;
extern U8G2_FOR_ADAFRUIT_GFX yazi;  // ekrana Türkçe harfli yazı yazar

void bileklikBaslat();  // setup() içinde bir kez

// --- Ekran ---

// Ekranın dikdörtgen bir parçası.
struct Kutu {
  int x;
  int y;
  int en;
  int boy;
};

constexpr int kKutuEnFazla = 16;

// Kutuyu zemin rengine boyar, yazıyı içine yazar (ortala: ortaya, değilse soldan).
// harf: yazının boyu (24, 18, 14, 12 ya da 10 piksel); yazı sığmazsa bir küçüğü denenir,
// 10 pikselle de sığmazsa bir boşluktan iki satıra bölünür.
// no: kutunun numarası (0-15). Kutunun yazısı, yeri ve renkleri değişmediyse hiçbir şey
// yapılmaz: ekrana yazmak yavaş, bu sırada nabız sensörünün ölçümleri kaçmasın.
void kutuYaz(int no, Kutu k, uint16_t zemin, uint16_t renk, int harf, bool kalin, bool ortala,
             const char* s);

// Bütün ekranı boyar; kutuların hatırladığı yazılar silinir (hepsi yeniden çizilir).
void ekraniTemizle(uint16_t renk);

uint16_t ekranRengi(Renk r);      // Belirsiz: gri
uint16_t zemindeYazi(Renk r);     // o renkte zeminde okunan yazı rengi
const char* renkAdi(Renk r);      // "KIRMIZI" ...

// --- LED şerit. Aynı renk yeniden verilirse bir şey yapılmaz. ---
void ledleriYak(Renk r);
void ledleriSondur();

void motor(bool acik);

// Düğme bırakılınca bir kez Kisa ya da Uzun döner (uzun: 0,8 saniye ve üstü), yoksa Yok.
// loop() her turda çağırmalı.
enum class Basis { Yok, Kisa, Uzun };
Basis dugmeBasisi(uint32_t simdiMs);

// Pil, yüzde (yaklaşık): 3,3 V → 0, 4,2 V → 100.
int pilYuzdesi();
