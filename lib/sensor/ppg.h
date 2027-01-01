// Nabız sensörünün (MAX30102) ham ışık değerlerinden bir okuma çıkarır. Bilekteki ve parmaktaki
// sensör için aynıdır; ikisinin birer Ppg'si olur.
//
// Sensör deriye kırmızı ve kızılötesi ışık tutar, geri gelen ışığı ölçer. Kalp her
// attığında deriye gelen kan artar, geri gelen ışık biraz azalır: değerlerde nabız
// dalgası görülür (PPG). Bu dosya bu değerlerden saniyede bir BileklikOkuma çıkarır;
// "nabız var / yok" kararını bileklik.h verir.
//
// Donanımdan bağımsızdır: bileklik yazılımı sensörün her örneğini ornekEkle() ile verir.
// Bu yüzden bilgisayarda sahte sinyallerle test edilir.
//
// Yöntem (son 8 saniyenin örneklerine bakılır):
//   - Temas: kızılötesi ışığın ortalaması düşükse sensör deriye değmiyor.
//   - Nabız dalgası: değerlerden 1 saniyelik ortalama çıkarılır (yavaş değişim gider),
//     0,1 saniyelik ortalamayla gürültü süzülür.
//   - Nabız: dalga kendini kaç saniyede bir tekrar ediyor? Dalga, kendisinin kaydırılmış
//     hâliyle karşılaştırılır (öz ilişki): en çok benzediği kaydırma, iki atım arası süredir.
//     Düzenli dalga iki, üç atım kaydırınca da benzer; en çok benzeyene yakın olan ilk
//     kaydırma seçilir. Benzerlik (0-100) okumanın kalitesidir: düzenli nabızda yüksek, gürültüde düşük.
//     Bilgisayardaki denemede gürültünün benzerliği 46'yı geçmedi (300 deneme), temiz
//     nabızda 80-99 çıktı; sınır 60.
//   - Nabız bulunamadı: dalga çok küçük (deriye değiyor ama nabız dalgası yok).
//   - Kıpırdama: listede ivmeölçer yok. Dalga büyük ama düzensizse ya da ortalama ışık çok
//     değiştiyse sinyal bozuk sayılır. Bozuk okuma "nabız yok" kararına katılmaz
//     (bileklik.h): kazazede kıpırdadı diye yanlış "nabız yok" çıkmaz.
//   - Oksijen (SpO2): kırmızı ve kızılötesi dalganın oranından (R), elektronik kaynaklarda
//     sık verilen yaklaşık formülle: SpO2 = 110 - 25 × R. Bu sensör için kalibre edilmedi.
//     Renge yalnız parmaktaki sensörün oksijeni girer.
// Sınırlar PpgAyarlari'nda; donanım gelince gerçek sinyalle denenip ayarlanacak.

#pragma once

#include <cstdint>

#include "bileklik.h"

struct PpgAyarlari {
  int ornekHz = 50;              // sensörün saniyedeki örneği
  int pencereSn = 8;             // karar için son 8 saniyeye bakılır
  float temasAlt = 30000;        // kızılötesi ortalaması bundan küçükse deriye değmiyor
  float dalgaAlt = 0.02f;        // dalga / ortalama ışık, yüzde: bundan küçükse nabız dalgası yok
  float dalgaUst = 3.0f;         // bundan büyük dalga kıpırdamadır
  float isikDegisimi = 5.0f;     // pencerede ortalama ışık yüzde bu kadar değiştiyse kıpırdama
  int kaliteAlt = 60;            // dalga var ama benzerlik bundan düşükse sinyal bozuk
  int nabizAlt = 30;             // aranan nabız aralığı, dakikada
  int nabizUst = 240;
};

class Ppg {
 public:
  explicit Ppg(const PpgAyarlari& ayar = PpgAyarlari{});

  // Sensörün bir örneği: kırmızı ve kızılötesi ışığın ham değeri.
  void ornekEkle(uint32_t kirmizi, uint32_t kizilotesi);

  // Son pencereden okuma. Saniyede bir çağrılır. zamanMs boş kalır: çanta mesajın geldiği
  // anı yazar. Pencere dolmadan sinyal bozuk (kıpırdama) sayılır: karar verilmez.
  BileklikOkuma okuma();

  // Bütün örnekleri siler (sensör sustu).
  void bosalt() {
    yaz_ = 0;
    adet_ = 0;
  }

  // Hesapta en çok bu kadar örnek tutulur (ör. saniyede 50 örnekle 12 saniye).
  static constexpr int kEnFazlaOrnek = 600;

 private:
  PpgAyarlari ayar_;
  float kirmizi_[kEnFazlaOrnek];  // son örnekler, halka biçiminde
  float kizilotesi_[kEnFazlaOrnek];
  int yaz_ = 0;
  int adet_ = 0;
  // Hesap için: pencerenin örnekleri eskiden yeniye, sonra süzülmüş dalgaları.
  float pencereKirmizi_[kEnFazlaOrnek];
  float pencereKizilotesi_[kEnFazlaOrnek];
  float dalgaKirmizi_[kEnFazlaOrnek];
  float dalgaKizilotesi_[kEnFazlaOrnek];
  float benzerlikler_[kEnFazlaOrnek / 2 + 2];  // her kaydırmadaki benzerlik
};
