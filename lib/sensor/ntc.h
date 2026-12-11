// Kanüldeki termistörden (NTC) nefes: ölçülen gerilimden nefesleri bulur.
//
// Kanülde iki termistör var: biri burun uçlarının arasında (ADS1115'in A0'ı), biri ağzın
// önünde (A1; elektronik ekibinin kararı, 11 Aralık 2026). Her birine bir NtcNefes bakar;
// hangisi nefes bulursa bileklik gönderir (donanim/bileklik/main.cpp). Kazazede nefes
// verirken sıcak hava termistörü ısıtır, nefes alırken dışarıdan gelen serin hava
// soğutur. Her nefeste sıcaklık bir kez yükselip iner. Termistörün direnci sıcaklıkla değişir; bileklikteki
// ADS1115 bölücüdeki gerilimi okur (bağlantı: donanim/README.md).
//
// Donanımdan bağımsızdır: bileklik yazılımı her ölçümü (volt) ornekEkle() ile verir. Bu
// yüzden bilgisayarda sahte sinyallerle test edilir. Bulunan nefesler KanulOkuma olarak
// kanul.h'ye gider; nefes hızı ve "nefes yok" kararını o verir.
//
// Yöntem:
//   - Gerilimden termistörün direnci, dirençten sıcaklık bulunur (B değeri formülü).
//   - Sıcaklık kısa bir ortalamayla (0,4 saniye) süzülür. Bilgisayardaki denemede ±0,05 °C
//     ölçüm gürültüsü hiç sahte nefes vermedi; ±0,08 °C'de 20 saniyede en çok bir sahte
//     nefes çıktı. Dakikada 60 nefes de doğru sayıldı. Gerçek gürültü donanımda ölçülecek.
//     Rüzgâr kanüle esip sıcaklığı oynatırsa sahte nefes görülebilir (açık konu).
//   - Nefes: sıcaklık en az 0,1 °C yükselip sonra en az 0,1 °C inince bir nefes sayılır
//     (tepeden geçince). Daha küçük dalgalanma gürültüdür. Yavaş ısınma ya da soğuma
//     (kanül yeni takıldı) tek başına nefes sayılmaz: yükselme ve inme ikisi de gerekir.
//   - Takılı: jak boşsa ya da kablo kopuksa gerilim 3,3 V'a çıkar; kısa devrede 0'a iner.
//     Bu iki durumda prob takılı değil sayılır.
// Bilinmeyen: kanül burundan çıkıp prob jakta kalırsa bu anlaşılmaz; sıcaklık dalgalanmaz,
// kanul.h 20 saniye sonra "nefes yok" der. Donanımla denenecek (açık konu).
// Sınırlar NtcAyarlari'nda; donanım gelince gerçek nefesle denenip ayarlanacak.

#pragma once

struct NtcAyarlari {
  int ornekHz = 20;            // saniyedeki ölçüm
  float besleme = 3.3f;        // bölücünün gerilimi, volt
  float sabitDirenc = 10000;   // 3V3 ile ölçüm noktası arasındaki direnç, ohm
  float direnc25 = 10000;      // termistörün 25 °C'deki direnci, ohm
  float beta = 3435;           // termistörün B değeri (veri sayfasından)
  float bosGerilim = 3.2f;     // bundan yüksek: jak boş ya da kablo kopuk
  float kisaGerilim = 0.1f;    // bundan düşük: kısa devre
  float enAzSalinim = 0.1f;    // °C: nefes için sıcaklığın en az bu kadar yükselip inmesi
  float yumusatmaSn = 0.4f;    // kısa ortalamanın süresi
};

class NtcNefes {
 public:
  explicit NtcNefes(const NtcAyarlari& ayar = NtcAyarlari{});

  // Yeni ölçüm: ölçüm noktasının gerilimi, volt. Döner: bu ölçümde bir nefes bitti mi.
  bool ornekEkle(float gerilim);

  bool takili() const { return takili_; }    // son ölçüme göre prob takılı mı
  float sicaklik() const { return ortalama_; }  // süzülmüş sıcaklık, °C (bilgi için)

  // Gerilimden sıcaklık, °C. Bölücü: 3V3 → sabit direnç → ölçüm noktası → termistör → GND.
  float sicaklikBul(float gerilim) const;

  static constexpr int kEnFazlaYumusatma = 50;  // kısa ortalamanın en çok örneği

 private:
  NtcAyarlari ayar_;
  bool takili_ = false;
  float son_[kEnFazlaYumusatma];  // kısa ortalama için son sıcaklıklar, halka biçiminde
  int yaz_ = 0;
  int adet_ = 0;
  float ortalama_ = 0;
  bool basladi_ = false;  // ilk ortalama alındı
  int yon_ = 0;       // 1: sıcaklık yükseliyor, -1: iniyor, 0: henüz belli değil
  float enCok_ = 0;   // yükselirken görülen en yüksek sıcaklık
  float enAz_ = 0;    // inerken görülen en düşük sıcaklık
};
