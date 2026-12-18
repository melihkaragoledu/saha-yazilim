// Göz modülünün yazılımı (ESP32-CAM, AI-Thinker).
//
// Modül bir gözlüğün içindedir; her kazazedede bir tane vardır ve ATT gelene kadar takılı
// kalır. Personel gözlüğü bileklikle birlikte takar (lastik kapak göze oturur). Ölçme
// zamanını merkez seçer: modüle "ölç" mesajı (GozIste) gönderir. Düğmeye basınca da ölçer.
//   1. Kızılötesi LED'ler yanar. Göz kızılötesini görmez, göz bebeği değişmez.
//   2. Yarım saniye kamera ışığa alışır, resimler atılır.
//   3. 1 saniye ışıksız resim çekilir (göz bebeğinin ilk çapı).
//   4. Beyaz LED yanar, 1 saniye daha resim çekilir (göz bebeği küçülür).
//   5. LED'ler söner; sonuç (lib/sensor/gozbebegi.h) merkeze gönderilir.
// Ölçüm güvenilir değilse (göz kapalı ya da kırpıldı, gözlük kaydı) sonuç "Bilinmiyor"
// olur; o da gönderilir, merkez eski sonucu değiştirmez, 15 saniye sonra yeniden ister.
// 1 dakika ölçülemezse merkez personeli çağırır: personel göz kapağını elle açar, gözlüğü
// düzeltir.
//
// Kartın kırmızı LED'i: ölçüm sürerken yanar. Sonuç gidince söner. Ölçülemediyse ya da ağ
// yoksa 2 saniye hızlı yanıp söner. Beklerken ağ yoksa yavaş yanıp söner.
//
// Bağlantılar: donanim/README.md. Resim 320 × 240, gri tonlu.

#include <Arduino.h>

#include "ag.h"
#include "ayar.h"
#include "esp_camera.h"
#include "gozbebegi.h"
#include "mesaj.h"

// Modülün önünde, gözün durduğu yerde 1 mm kaç piksel. Modül bir cetvele tutulup ölçülür
// (donanim/README.md, "Derleme ve yükleme"). Yanlışsa hız yanlış hesaplanır.
constexpr float kPikselMm = 8;

// Kameranın pozlaması elle verilir: otomatik pozlama beyaz ışık yanınca resmi karartır,
// göz bebeğinin eşiği oynar. Değerler donanımla ayarlanır (göz bebeği koyu, iris gri,
// deri açık görünmeli; seri ekranda "fark" en az 60 olmalı).
constexpr int kPozlama = 300;  // 0-1200
constexpr int kKazanc = 5;     // 0-30

constexpr int kBeyazLed = 12;   // 1K → 2N2222; açılışta düşük kalır
constexpr int kDugme = 13;      // öbür ucu GND
constexpr int kKizilotesi = 14; // 1K → 2N2222
constexpr int kKirmiziLed = 33; // kartın üstünde; LOW yanar
constexpr int kFlas = 4;        // kartın flaş LED'i: hep kapalı

GozAyarlari ayar;
IsikTepkisi tepki;

void kirmizi(bool yanik) { digitalWrite(kKirmiziLed, yanik ? LOW : HIGH); }

// Kırmızı LED süre boyunca hızlı yanıp söner.
void yanipSon(uint32_t sureMs) {
  const uint32_t bas = millis();
  while (millis() - bas < sureMs) {
    kirmizi((millis() - bas) % 200 < 100);
    delay(10);
  }
  kirmizi(false);
}

bool kamerayiBaslat() {
  camera_config_t c = {};
  c.pin_pwdn = 32;
  c.pin_reset = -1;
  c.pin_xclk = 0;
  c.pin_sccb_sda = 26;
  c.pin_sccb_scl = 27;
  c.pin_d7 = 35;
  c.pin_d6 = 34;
  c.pin_d5 = 39;
  c.pin_d4 = 36;
  c.pin_d3 = 21;
  c.pin_d2 = 19;
  c.pin_d1 = 18;
  c.pin_d0 = 5;
  c.pin_vsync = 25;
  c.pin_href = 23;
  c.pin_pclk = 22;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_GRAYSCALE;
  c.frame_size = FRAMESIZE_QVGA;  // 320 × 240
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;  // hep en son resim
  if (esp_camera_init(&c) != ESP_OK) return false;

  sensor_t* s = esp_camera_sensor_get();
  s->set_exposure_ctrl(s, 0);
  s->set_aec_value(s, kPozlama);
  s->set_gain_ctrl(s, 0);
  s->set_agc_gain(s, kKazanc);
  return true;
}

// Resmin çekildiği an (ms, millis() ile aynı saat).
uint32_t resimZamani(const camera_fb_t* r) {
  return static_cast<uint32_t>(r->timestamp.tv_sec * 1000 + r->timestamp.tv_usec / 1000);
}

GozTepkisi olc() {
  kirmizi(true);
  digitalWrite(kKizilotesi, HIGH);

  // Kamera ışığa alışsın: yarım saniyenin resimleri atılır.
  const uint32_t bas = millis();
  while (millis() - bas < 500) {
    camera_fb_t* r = esp_camera_fb_get();
    if (r != nullptr) esp_camera_fb_return(r);
  }

  tepki.basla();
  const uint32_t isikMs = millis() + 1000;  // beyaz ışığın yanacağı an
  bool isikYandi = false;
  int fark = 0;  // son resimde en karanlık yer ile resmin ortalaması arasındaki fark
  while (static_cast<int32_t>(millis() - isikMs) <= 1000) {
    if (!isikYandi && static_cast<int32_t>(millis() - isikMs) >= 0) {
      digitalWrite(kBeyazLed, HIGH);
      isikYandi = true;
    }
    camera_fb_t* r = esp_camera_fb_get();
    if (r == nullptr) continue;
    const int32_t ms = static_cast<int32_t>(resimZamani(r) - isikMs);
    const GozBebegi b = gozBebegiBul(r->buf, r->width, r->height, ayar);
    fark = b.fark;
    esp_camera_fb_return(r);
    tepki.ekle(ms, b.bulundu ? b.cap : -1);
  }
  digitalWrite(kBeyazLed, LOW);
  digitalWrite(kKizilotesi, LOW);

  const GozTepkisi sonuc = tepki.sonuc();
  Serial.printf("önce %.2f mm, sonra %.2f mm, hız %.2f mm/sn, fark %d -> %d\n", tepki.onceMm(),
                tepki.sonraMm(), tepki.hiz(), fark, static_cast<int>(sonuc));
  return sonuc;
}

void setup() {
  Serial.begin(115200);
  pinMode(kFlas, OUTPUT);
  digitalWrite(kFlas, LOW);
  pinMode(kBeyazLed, OUTPUT);
  digitalWrite(kBeyazLed, LOW);
  pinMode(kKizilotesi, OUTPUT);
  digitalWrite(kKizilotesi, LOW);
  pinMode(kKirmiziLed, OUTPUT);
  kirmizi(false);
  pinMode(kDugme, INPUT_PULLUP);

  ayar.pikselMm = kPikselMm;
  tepki = IsikTepkisi(ayar);
  if (!kamerayiBaslat()) {
    Serial.println("Kamera bulunamadı");
    while (true) yanipSon(1000);  // kamera yoksa hep yanıp söner
  }
  agiBaslat();
}

// Merkez bu modüle "ölç" dedi mi? Bekleyen bütün mesajlar okunur: ölçüm sürerken gelen eski
// istekler de bitsin, arka arkaya iki kez ölçülmesin.
bool olcDenildi() {
  bool istendi = false;
  uint8_t m[kMesajEnFazlaBayt];
  int n = gelenMesaj(m);
  while (n > 0) {
    MesajTuru tur = MesajTuru::GozIste;
    int kit = 0;
    int kazazede = -1;
    if (baslikOku(m, n, tur, kit, kazazede) && tur == MesajTuru::GozIste && kit == kKitNo &&
        kazazede == kKazazedeNo) {
      istendi = true;
    }
    n = gelenMesaj(m);
  }
  return istendi;
}

void olcVeGonder() {
  const GozTepkisi sonuc = olc();
  olcDenildi();  // ölçüm sürerken gelen istekler atılır
  // Mesaj kaybolursa diye üç kez gönderilir. Arada bekleme kısa: merkez üçünü de aynı ölçüm
  // sayar, sonuç değişmez.
  uint8_t m[kMesajEnFazlaBayt];
  const int n = gozMesaji(kKitNo, kKazazedeNo, sonuc, m);
  for (int i = 0; i < 3; ++i) {
    merkezeGonder(m, n);
    delay(50);
  }
  kirmizi(false);
  if (sonuc == GozTepkisi::Bilinmiyor || !agaBagli()) yanipSon(2000);
}

void loop() {
  // Beklerken ağ yoksa kırmızı LED yavaş yanıp söner.
  kirmizi(!agaBagli() && millis() % 1000 < 500);

  if (olcDenildi()) {
    olcVeGonder();
    return;
  }
  if (digitalRead(kDugme) != LOW) {
    delay(10);
    return;
  }
  delay(30);  // düğmenin titremesi geçsin
  if (digitalRead(kDugme) != LOW) return;
  olcVeGonder();
  while (digitalRead(kDugme) == LOW) delay(10);  // düğme bırakılana kadar bekle
}
