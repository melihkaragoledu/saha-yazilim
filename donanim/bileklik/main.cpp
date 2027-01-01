// Kazazede bilekliği (ESP32-S3 Super Mini). Bağlantılar ve ağ donanim/README.md'de.
//
// Ne yapar:
//   - İki nabız sensöründen (MAX30102) saniyede 50'şer ölçüm alır: biri bilekte, biri
//     parmakta (kabloyla bağlı). Saniyede bir ikisinin de nabzını, oksijenini ve sinyal
//     kalitesini bulur (lib/sensor/ppg.h), merkeze ayrı ayrı gönderir.
//   - Çalışmayan sensörü (kablosu çıkmış) 10 saniyede bir yeniden arar.
//   - Düğmeye basılınca merkeze "düğme" mesajı gönderir: tablette bu kazazedenin sayfası açılır.
//     Motor kısa titrer; personel basıldığını anlar.
//   - Merkezden saniyede bir gelen rengi ve değerleri ekranda, rengi LED'lerde gösterir.
//     Bu kazazede sıradakiyse LED'ler yanıp söner (lib/desen/desen.h). Tablette "Bul"a
//     basıldıysa beyaz ile kendi rengi arasında yanıp söner.
//   - Merkezden 5 saniye haber gelmezse renk gösterilmez: eski renk yanıltabilir.
//
// Kararları (hangi sensörün nabzı, nabız var mı, renk) merkez verir; bileklik yalnız ölçer ve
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

// Bir nabız sensörü ve ölçtükleri.
struct Olcer {
  MAX30105 sensor;  // MAX30102 de bu sınıfla kullanılır
  bool calisiyor = false;
  Ppg ppg;
  BileklikOkuma okuma;  // son saniyenin okuması
  // Son saniyedeki kızılötesi ışığın toplamı ve örnek sayısı. Ortalaması seri ekrana yazılır:
  // ppg.h'deki temasAlt ("deriye değiyor mu" sınırı) bu değere bakılarak seçilir.
  uint32_t isikToplami = 0;
  int isikAdedi = 0;
};

Olcer bilek;
Olcer parmak;
uint32_t aramaMs = 0;  // çalışmayan sensörün son arandığı an

BileklikIsigi isik;     // sıradaki kazazede
BileklikIsigi bulIsigi;  // tablette "Bul"a basıldı

// Merkezden gelen son durum.
Degerler durum;
bool durumGeldi = false;
uint32_t durumMs = 0;

uint32_t saniyeMs = 0;   // saniyede bir yapılan işlerin son zamanı
bool basildi = false;    // düğmeye en az bir kez basıldı
uint32_t basisMs = 0;    // düğmeye en son basıldığı an

const int kBasisTitresimi[] = {200, 0};  // düğmeye basılınca 0,2 saniye titrer

uint8_t mesaj[kMesajEnFazlaBayt];

bool renkGuncel(uint32_t simdi) { return durumGeldi && simdi - durumMs < 5000; }

void sensoruBaslat(Olcer& o, TwoWire& hat) {
  o.calisiyor = o.sensor.begin(hat, I2C_SPEED_FAST);
  if (!o.calisiyor) return;
  // Işık gücü 60, 4 ölçümün ortalaması, kırmızı + kızılötesi, saniyede 200 ölçüm
  // (ortalamayla 50: ppg.h), ölçüm süresi 411 µs, aralık 4096.
  o.sensor.setup(60, 4, 2, 200, 411, 4096);
}

void sensoruOku(Olcer& o) {
  if (!o.calisiyor) return;
  o.sensor.check();  // sensörde biriken ölçümleri alır
  while (o.sensor.available()) {
    const uint32_t kizilotesi = o.sensor.getFIFOIR();
    o.ppg.ornekEkle(o.sensor.getFIFORed(), kizilotesi);
    o.isikToplami += kizilotesi;
    ++o.isikAdedi;
    o.sensor.nextSample();
  }
}

// Saniyede bir: son saniyenin okumasını hazırlar. Döner: ışığın ortalaması; örnek yoksa 0.
int okumayiHazirla(Olcer& o) {
  if (o.isikAdedi == 0) {  // sensör sustu: eski ölçümler yeniymiş gibi gönderilmez
    o.calisiyor = false;
    o.ppg.bosalt();
    o.okuma = BileklikOkuma{};  // "deriye değmiyor"
    return 0;
  }
  o.okuma = o.ppg.okuma();
  const int ortalama = o.isikToplami / o.isikAdedi;
  o.isikToplami = 0;
  o.isikAdedi = 0;
  return ortalama;
}

void susanSensoruAra(uint32_t simdi) {
  if (simdi - aramaMs < 10000) return;
  aramaMs = simdi;
  if (!bilek.calisiyor) sensoruBaslat(bilek, Wire);
  if (!parmak.calisiyor) sensoruBaslat(parmak, Wire1);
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
    if (tur == MesajTuru::Bul) bulIsigi.yanipSon(simdi);
    if (tur == MesajTuru::Durum && durumOku(m, durum)) {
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
  // Aranıyor: yarım saniye beyaz, yarım saniye kendi rengi. Rengi yoksa beyaz yanıp söner.
  if (bulIsigi.yanipSonuyor(simdi)) {
    if (bulIsigi.yanik(simdi)) ledleriYak(Renk::Belirsiz);  // belirsizin ışığı beyaz
    else if (renkGuncel(simdi) && durum.renk != Renk::Belirsiz) ledleriYak(durum.renk);
    else ledleriSondur();
    return;
  }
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

// Sensörün ekrandaki satırı; sorun yoksa boş.
const char* sensorYazisi(const Olcer& o, const char* degmiyor, const char* bekleniyor) {
  if (!o.okuma.temas) return degmiyor;
  if (o.okuma.kipirdama) return bekleniyor;
  return "";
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

  // Sensörler: personel takarken neyin eksik olduğunu görür.
  satirYaz(2, sensorYazisi(bilek, "Bileğe değmiyor", "Bilek bekleniyor"));
  satirYaz(3, sensorYazisi(parmak, "Parmağa değmiyor", "Parmak bekleniyor"));

  std::snprintf(s, sizeof s, "Pil %%%d", pilYuzdesi());
  satirYaz(4, s);
}

void seriyeYaz(const char* ad, const BileklikOkuma& o, int ortalamaIsik) {
  Serial.printf("%s: nabız %d kalite %d temas %d ışık %d kıpırdama %d spo2 %d | ağ %d\n", ad,
                o.nabiz, o.kalite, o.temas, ortalamaIsik, o.kipirdama, o.spo2, agaBagli());
}

void saniyedeBir(uint32_t simdi) {
  if (simdi - saniyeMs < 1000) return;
  saniyeMs = simdi;

  const int bilekIsik = okumayiHazirla(bilek);
  const int parmakIsik = okumayiHazirla(parmak);
  merkezeGonder(mesaj, bileklikMesaji(kKitNo, kKazazedeNo, bilek.okuma, mesaj));
  merkezeGonder(mesaj, parmakMesaji(kKitNo, kKazazedeNo, parmak.okuma, mesaj));

  ekraniCiz(simdi);

  // Bilgisayara bağlıyken ölçümler izlenebilir (pio device monitor).
  seriyeYaz("bilek", bilek.okuma, bilekIsik);
  seriyeYaz("parmak", parmak.okuma, parmakIsik);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  bileklikBaslat();

  Wire.begin(kSda, kScl);
  Wire1.begin(kParmakSda, kParmakScl);
  sensoruBaslat(bilek, Wire);
  sensoruBaslat(parmak, Wire1);
  if (!bilek.calisiyor) Serial.println("Bilekteki MAX30102 bulunamadı");
  if (!parmak.calisiyor) Serial.println("Parmaktaki MAX30102 bulunamadı");

  agiBaslat();
}

void loop() {
  const uint32_t simdi = millis();
  sensoruOku(bilek);
  sensoruOku(parmak);
  mesajlariAl(simdi);
  dugmeyeBak(simdi);
  ledleriGuncelle(simdi);
  saniyedeBir(simdi);
  susanSensoruAra(simdi);
}
