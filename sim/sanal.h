// Sanal kazazede: simülatörde kazazedenin gerçek durumu ve sensörlerinin gönderdiği
// sahte okumalar. Yalnız bilgisayarda kullanılır; ESP32'ye girmez.
//
// Cihazların gerçek sınıfı (Bileklik) burada üretilen okumaları alır;
// yani simülatör, donanım gelince sürücülerin yapacağı işi taklit eder:
// bilek ve parmak cihazı saniyede birer okuma gönderir: temas, kıpırdama, kalite, nabız, oksijen.

#pragma once

#include <cstdint>

#include "canta.h"

// Küçük, tekrarlanabilir rastgele sayı üreteci (xorshift32): aynı tohum aynı simülasyonu
// verir, böylece bir hata tekrar üretilebilir.
class Rastgele {
 public:
  explicit Rastgele(uint32_t tohum) {
    s_ = tohum;
    if (s_ == 0) s_ = 1;  // 0'dan hep 0 çıkar
  }
  uint32_t sayi();
  int aralik(int alt, int ust);  // alt ile ust arası, ikisi de dahil
  bool olasilik(int yuzde);      // yüzde olasılıkla true

 private:
  uint32_t s_;
};

// Kazazedenin gerçek durumu: sensörlerin ölçmeye çalıştığı.
struct Fizyoloji {
  int nabiz = 85;  // dakikadaki nabız; 0 = nabız yok
  int spo2 = 98;   // oksijen yüzdesi
};

// Durum basMs ile bitisMs arasında hedefe doğru değişir: sayılar doğrusal kayar. basMs == bitisMs ani değişimdir (ör. nabzın durması).
struct Degisim {
  uint32_t basMs = 0;
  uint32_t bitisMs = 0;
  Fizyoloji hedef;
};

// Sensörün başına gelen sorun.
enum class Ariza {
  BilekCikti,     // bilek cihazı deriye değmiyor (personel takana kadar)
  ParmakCikti,    // parmak cihazı çıktı (personel takana kadar)
  ParmakPilBitti, // parmak cihazı okuma göndermiyor (personel değiştirene kadar)
  Kipirdama       // kazazede kıpırdıyor: okumalar bozuk (sureMs boyunca)
};

struct ArizaOlayi {
  uint32_t zamanMs = 0;
  Ariza tur = Ariza::Kipirdama;
  int32_t sureMs = 0;  // yalnız kıpırdamada
};

constexpr int kEnFazlaDegisim = 6;
constexpr int kEnFazlaAriza = 4;

// Senaryodaki bir kazazede: başlangıç durumu, zamanla değişimi ve sensör arızaları.
struct SanalKazazede {
  const char* ad = "";  // günlükte görünen kısa tarif, ör. "bacağı kırık"
  Yas yas = Yas::Yetiskin;
  Fizyoloji bas;
  Degisim degisim[kEnFazlaDegisim];
  int degisimSayisi = 0;
  ArizaOlayi ariza[kEnFazlaAriza];
  int arizaSayisi = 0;
  bool parmakYarali = false;     // parmak cihazı takılamıyor
  uint8_t oyku = 0;              // personelin ilk ziyarette işaretlediği olay (değerlerin toplamı)

  // t anındaki gerçek durum.
  Fizyoloji durum(uint32_t t) const;

  SanalKazazede& degis(uint32_t basMs, uint32_t bitisMs, const Fizyoloji& hedef);
  SanalKazazede& arizaEkle(uint32_t zamanMs, Ariza tur, int32_t sureMs = 0);
};

// Kazazedenin üzerindeki sensörler: takılı mı, çıktı mı; her saniye okuma gönderirler.
class SanalSensorler {
 public:
  void cihazlariTak(const SanalKazazede& s);
  bool takildi() const { return bilek_ != Hal::Takilmadi; }

  // Yerinden çıkmış ya da pili bitmiş sensör var mı? Personel başına gelince görür.
  bool sorunVar() const;
  // Personel sorunlu sensörleri yerine takar ya da değiştirir.
  void duzelt();

  // t anının arızalarını uygular; sensörlerin bu saniyedeki okumalarını mesaj olarak
  // çantaya gönderir. kazazede: sensörlerin taşıdığı kazazede numarası (bilekliğin yeri).
  void saniye(const SanalKazazede& s, uint32_t t, Rastgele& r, Canta& canta, int kazazede);

 private:
  enum class Hal { Takilmadi, Takili, Cikti, PilBitti };

  Hal bilek_ = Hal::Takilmadi;
  Hal parmak_ = Hal::Takilmadi;
  int arizaSirasi_ = 0;            // uygulanan arıza sayısı
  uint32_t kipirdamaBitisMs_ = 0;  // kıpırdama sürüyorsa bitişi
  bool kipirdiyor_ = false;
};
