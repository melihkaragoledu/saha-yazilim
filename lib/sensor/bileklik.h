// Bilekteki ve parmaktaki cihazdan gelen okumaları değerlendirir. İkisi de aynı biçimde okuma
// gönderir, aynı kurallarla değerlendirilir. Renge bilekten nabız, parmaktan oksijen girer;
// parmağın nabzı yalnız bilek cihazını denetler (akis.h, anlikBulgular).
//
// Donanımdan bağımsızdır: sensör sürücüsü (donanım gelince yazılacak) bilekliğin
// gönderdiği her okumayı BileklikOkuma'ya çevirip ekle() ile verir. Saat de
// dışarıdan verilir; bu yüzden bilgisayarda test edilir.
//
// Asıl iş "nabız yok" ile "sensör emin değil" durumlarını ayırmak. Triyaj motoru
// "nabız yok"u kritik değer sayar ve uyarı verir; kazazede kıpırdadı ya da kayış
// çıktı diye yanlış uyarı çıkmamalı. Kurallar (süreler varsayılan ayarlarla):
//   - Nabız var: son 10 saniyedeki okumaların en az %60'ında kazazede kıpırdamıyor,
//     sensör deriye değiyor ve makul bir nabız bulunuyor.
//   - Nabız yok: son 10 saniyedeki okumaların hepsinde kazazede kıpırdamıyor ve
//     sensör deriye değiyor, ama nabız bulunamıyor. Kıpırdama ya da temas kopması
//     varken bu karar verilmez.
//   - İkisi de değilse sensör kararsızdır; yeni karar verilmez.
//   - "Nabız var" kararı kazazede kıpırdarken 30 saniye, cihaz çıkmışsa ya da haber
//     gelmiyorsa 5 saniye korunur, sonra bilinmiyor olur. "Nabız yok"
//     kararı, bileklik yeniden geçerli bir nabız okuyana kadar kalır: gerçek bir
//     "nabız yok"u kaçırmak, yanlış bir uyarıdan daha zararlıdır.
//
// Oksijen (SpO2) yalnız nabız bulunan okumalardan alınır: nabız yoksa oksijen de bilinmez.
// Süreler ve sınırlar BileklikAyarlari'nda; donanım gelince denenip ayarlanacak.

#pragma once

#include <cstdint>

#include "sensor.h"
#include "triyaj.h"  // Cevap

// Cihazın gönderdiği bir okuma. Bileklik saniyede yaklaşık bir okuma gönderir.
struct BileklikOkuma {
  uint32_t zamanMs = 0;    // çanta ünitesinin saatine göre okuma zamanı
  bool temas = false;      // sensör deriye değiyor mu?
  bool kipirdama = false;  // ivmeölçer kıpırdama görüyor mu? (ivmeölçer yoksa hep false)
  int kalite = 0;          // sinyal kalitesi, 0-100 (sensörün kendi güven değeri)
  int nabiz = 0;           // dakikadaki nabız; 0 = nabız bulunamadı
  int spo2 = 0;            // oksijen yüzdesi; 0 = ölçülemedi
};

struct BileklikAyarlari {
  int32_t pencereMs = 10000;  // karar için son 10 saniyedeki okumalara bakılır
  int enAzOkuma = 6;          // pencerede bundan az okuma varsa karar verilmez
  int nabizVarOrani = 60;     // "nabız var" için gereken iyi okuma oranı (yüzde)
  int kaliteAlt = 50;         // bundan düşük kaliteli okuma "nabız bulunamadı" sayılır
  int nabizAlt = 30;          // bu aralığın dışındaki nabız gürültü sayılır
  int nabizUst = 250;
  int32_t kayipMs = 5000;     // bu süre okuma gelmezse bileklik kayıp sayılır
  int32_t tutmaMs = 30000;    // "nabız var" kararı bu süre korunur
  int32_t cikisMs = 5000;     // cihaz çıktıysa ya da kayıpsa bu süre korunur
};

class Bileklik {
 public:
  explicit Bileklik(const BileklikAyarlari& ayar = BileklikAyarlari{});

  // Yeni okuma. Okumalar zaman sırasıyla gelmeli; sondakinden eski okuma yok sayılır.
  void ekle(const BileklikOkuma& o);

  SensorDurumu durum(uint32_t simdiMs) const;
  Cevap nabizVar(uint32_t simdiMs) const;  // triyaj motorundaki Bulgular::nabizVar
  int nabiz(uint32_t simdiMs) const;       // dakikadaki nabız; -1 = yok ya da bilinmiyor
  int spo2(uint32_t simdiMs) const;        // oksijen yüzdesi; -1 = bilinmiyor

  // Son okumalar burada tutulur. Saniyede 6'dan fazla okuma gelirse pencerenin
  // yalnızca son 64 okumasına bakılır.
  static constexpr int kKapasite = 64;

 private:
  SensorDurumu degerlendir(uint32_t simdiMs);
  const BileklikOkuma& sondan(int i) const;  // i. en yeni okuma (0 = son okuma)

  BileklikAyarlari ayar_;
  BileklikOkuma tampon_[kKapasite];
  int yaz_ = 0;   // sıradaki okumanın yazılacağı yer
  int adet_ = 0;  // tampondaki okuma sayısı
  uint32_t sonMs_ = 0;    // son okumanın zamanı
  uint32_t temasMs_ = 0;  // sensörün deriye son değmeye başladığı zaman
  SensorDurumu anlik_ = SensorDurumu::BagliDegil;  // son okumadaki durum

  Cevap karar_ = Cevap::Bilinmiyor;  // son geçerli karar
  uint32_t kararMs_ = 0;
  int nabiz_ = -1;  // son "nabız var" kararındaki değerler
  int spo2_ = -1;
};
