// Kazazede bilekliği (XIAO ESP32S3). Bağlantılar ve ağ donanim/README.md'de.
//
// Ne yapar:
//   - Nabız sensöründen (MAX30102) saniyede 50 ölçüm alır. Saniyede bir nabzı ve sinyalin
//     kalitesini bulur (lib/sensor/ppg.h), merkeze gönderir.
//   - Oksijen parmaktaki cihazdan gelecek. Cihaz henüz seçilmedi: bağlantısı burada yok.
//     Seçilince okuması parmakMesaji ile gönderilir (lib/haber/mesaj.h).
//   - Düğmeye basılınca merkeze "düğme" mesajı gönderir: bu kazazedenin ziyareti başlar.
//     Motor kısa titrer; personel basıldığını anlar.
//   - Merkezden saniyede bir gelen rengi ve değerleri ekranda, rengi LED'lerde gösterir.
//     Bu kazazede sıradakiyse LED'ler yanıp söner (lib/desen/desen.h).
//   - Merkezden 5 saniye haber gelmezse renk gösterilmez: eski renk yanıltabilir.
//
// Kararları (nabız var mı, renk) merkez verir; bileklik yalnız ölçer ve
// gösterir. Kodda bekleme (delay) yok: loop() her turda işlere bakar, zamanı gelmeyeni
// atlar. Böylece nabız sensörünün ölçümleri kaçmaz: SparkFun kütüphanesi sensörden okuduğu
// ölçümlerin en son 4'ünü saklar (50 ölçüm/sn'de 80 ms), loop()'un bir turu bundan kısa
// sürmeli. En uzun iş ekranı çizmek: bütün ekran değişince yaklaşık 40 ms.

#include <Arduino.h>
#include <MAX30105.h>
#include <Wire.h>

#include <cstdio>

#include "ag.h"
#include "ayar.h"
#include "bileklik_donanimi.h"
#include "desen.h"
#include "mesaj.h"
#include "ppg.h"

namespace {

MAX30105 nabizSensoru;  // MAX30102 de bu sınıfla kullanılır
bool nabizSensoruVar = false;

Ppg ppg;
BileklikIsigi isik;

// Merkezden gelen son durum.
Degerler durum;
bool ziyarette = false;
bool durumGeldi = false;
uint32_t durumMs = 0;

BileklikOkuma sonOkuma;  // nabız sensörünün son okuması

// Son saniyedeki kızılötesi ışığın toplamı ve örnek sayısı. Ortalaması seri ekrana yazılır:
// ppg.h'deki temasAlt ("deriye değiyor mu" sınırı) bu değere bakılarak seçilir.
uint32_t isikToplami = 0;
int isikAdedi = 0;

uint32_t saniyeMs = 0;   // saniyede bir yapılan işlerin son zamanı
bool basildi = false;    // düğmeye en az bir kez basıldı
uint32_t basisMs = 0;    // düğmeye en son basıldığı an

const int kBasisTitresimi[] = {200, 0};  // düğmeye basılınca 0,2 saniye titrer

uint8_t mesaj[kMesajEnFazlaBayt];

bool renkGuncel(uint32_t simdi) { return durumGeldi && simdi - durumMs < 5000; }

void nabizSensorunuOku() {
  if (!nabizSensoruVar) return;
  nabizSensoru.check();  // sensörde biriken ölçümleri alır
  while (nabizSensoru.available()) {
    const uint32_t kizilotesi = nabizSensoru.getFIFOIR();
    ppg.ornekEkle(nabizSensoru.getFIFORed(), kizilotesi);
    isikToplami += kizilotesi;
    ++isikAdedi;
    nabizSensoru.nextSample();
  }
}

void mesajlariAl(uint32_t simdi) {
  uint8_t m[kMesajEnFazlaBayt];
  for (;;) {
    const int n = gelenMesaj(m);
    if (n == 0) return;
    MesajTuru tur = MesajTuru::Dugme;
    int kit = 0;
    int kazazede = -1;
    if (!baslikOku(m, n, tur, kit, kazazede)) continue;
    if (kit != kKitNo || kazazede != kKazazedeNo) continue;  // başka bilekliğin mesajı
    if (tur == MesajTuru::YanipSon) isik.yanipSon(simdi);
    if (tur == MesajTuru::Durum && durumOku(m, durum, ziyarette)) {
      durumGeldi = true;
      durumMs = simdi;
    }
  }
}

void dugmeyeBak(uint32_t simdi) {
  if (dugmeBasisi(simdi) != Basis::Yok) {
    merkezeGonder(mesaj, dugmeMesaji(kKitNo, kKazazedeNo, mesaj));
    basildi = true;
    basisMs = simdi;
  }
  motor(basildi && desenAcik(kBasisTitresimi, static_cast<int32_t>(simdi - basisMs)));
}

void ledleriGuncelle(uint32_t simdi) {
  if (!renkGuncel(simdi)) {
    ledleriSondur();
    return;
  }
  // Sıradaki kazazede buysa yanıp söner (personel kolay bulsun), değilse sürekli yanar.
  if (isik.yanipSonuyor(simdi) && !isik.yanik(simdi)) {
    ledleriSondur();
    return;
  }
  ledleriYak(durum.renk);
}

// Ekran: üstte rengin bandı (bilekliğin numarası ve renk), altında 5 satır yazı.
void bantYaz(Renk r, const char* ust, const char* alt) {
  kutuYaz(0, {0, 0, kEkranEn, 44}, ekranRengi(r), zemindeYazi(r), 24, true, true, ust);
  kutuYaz(1, {0, 44, kEkranEn, 36}, ekranRengi(r), zemindeYazi(r), 18, true, true, alt);
}

void satirYaz(int satir, const char* s) {
  kutuYaz(2 + satir, {0, 80 + satir * 32, kEkranEn, 32}, ST77XX_BLACK, ST77XX_WHITE, 18, false,
          false, s);
}

void ekraniCiz(uint32_t simdi) {
  char ad[8];
  std::snprintf(ad, sizeof ad, "H%02d", kKazazedeNo + 1);
  const bool guncel = renkGuncel(simdi);
  if (guncel) {
    bantYaz(durum.renk, ad, renkAdi(durum.renk));
  } else if (agaBagli()) {
    bantYaz(Renk::Belirsiz, ad, "RENK BEKLENİYOR");
  } else {
    bantYaz(Renk::Belirsiz, ad, "BAĞLANTI YOK");
  }

  // Değerler merkezin hesapladığı değerlerdir (renk de bunlardan çıkar). "-": bilinmiyor.
  char s[48];
  if (guncel && durum.nabizVar == Cevap::Hayir) {
    std::snprintf(s, sizeof s, "Nabız yok");
  } else if (guncel && durum.nabiz >= 0) {
    std::snprintf(s, sizeof s, "Nabız %d /dk", durum.nabiz);
  } else {
    std::snprintf(s, sizeof s, "Nabız -");
  }
  satirYaz(0, s);

  if (guncel && durum.spo2 >= 0) {
    std::snprintf(s, sizeof s, "Oksijen %%%d", durum.spo2);
  } else {
    std::snprintf(s, sizeof s, "Oksijen -");
  }
  satirYaz(1, s);

  // Cihazlar: personel takarken neyin eksik olduğunu görür. Parmağın durumu merkezden gelir.
  if (!sonOkuma.temas) {
    satirYaz(2, "Bileğe değmiyor");
  } else if (sonOkuma.kipirdama) {
    satirYaz(2, "Sinyal bekleniyor");
  } else {
    satirYaz(2, "");
  }
  const bool parmakVar = durum.parmak == SensorDurumu::Okuyor ||
                         durum.parmak == SensorDurumu::Gecerli ||
                         durum.parmak == SensorDurumu::Kararsiz;
  satirYaz(3, guncel && !parmakVar ? "Parmak cihazı yok" : "");

  if (guncel && ziyarette) {
    std::snprintf(s, sizeof s, "Pil %%%d  Ziyarette", pilYuzdesi());
  } else {
    std::snprintf(s, sizeof s, "Pil %%%d", pilYuzdesi());
  }
  satirYaz(4, s);
}

void saniyedeBir(uint32_t simdi) {
  if (simdi - saniyeMs < 1000) return;
  saniyeMs = simdi;

  sonOkuma = ppg.okuma();
  merkezeGonder(mesaj, bileklikMesaji(kKitNo, kKazazedeNo, sonOkuma, mesaj));

  ekraniCiz(simdi);

  // Son saniyedeki kızılötesi ışığın ortalaması; sensör yoksa 0.
  int ortalamaIsik = 0;
  if (isikAdedi > 0) ortalamaIsik = isikToplami / isikAdedi;
  isikToplami = 0;
  isikAdedi = 0;

  // Bilgisayara bağlıyken ölçümler izlenebilir (pio device monitor).
  Serial.printf("nabız %d kalite %d temas %d ışık %d kıpırdama %d spo2 %d | ağ %d\n",
                sonOkuma.nabiz, sonOkuma.kalite, sonOkuma.temas, ortalamaIsik,
                sonOkuma.kipirdama, sonOkuma.spo2, agaBagli());
}

}  // namespace

void setup() {
  Serial.begin(115200);
  bileklikBaslat();

  Wire.begin(kSda, kScl);
  Wire.setClock(400000);
  nabizSensoruVar = nabizSensoru.begin(Wire, I2C_SPEED_FAST);
  if (nabizSensoruVar) {
    // Işık gücü 60, 4 ölçümün ortalaması, kırmızı + kızılötesi, saniyede 200 ölçüm
    // (ortalamayla 50: ppg.h), ölçüm süresi 411 µs, aralık 4096.
    nabizSensoru.setup(60, 4, 2, 200, 411, 4096);
  } else {
    Serial.println("MAX30102 bulunamadı");
  }

  agiBaslat();
}

void loop() {
  const uint32_t simdi = millis();
  nabizSensorunuOku();
  mesajlariAl(simdi);
  dugmeyeBak(simdi);
  ledleriGuncelle(simdi);
  saniyedeBir(simdi);
}
