// Göz bebeğinin ışığa tepkisi: kameranın resimlerinden göz bebeğini bulur, beyaz ışık
// yanınca ne kadar ve ne hızla küçüldüğüne bakar.
//
// Göz modülü (ESP32-CAM) bir gözlüğün içindedir; gözlük kazazedeye takılır, kapalı göz
// kapağı elle açılır. Kızılötesi LED'ler gözü aydınlatır; kızılötesinde
// göz bebeği resmin en karanlık yuvarlak lekesidir, iris ondan açık, deri daha da açıktır.
// Modül 1 saniye ışıksız çeker, sonra beyaz LED'i yakar ve 1 saniye daha çeker.
//
// Donanımdan bağımsızdır: modülün yazılımı her resmi gozBebegiBul()'a, bulunan çapı da
// IsikTepkisi'ne verir. Bu yüzden bilgisayarda sahte resimlerle test edilir.
//
// Bir resimde göz bebeği (gozBebegiBul):
//   1. Resmin ortasında en karanlık nokta aranır (5 × 5 noktanın ortalaması). Resmin
//      ortalamasından en az 30 koyu değilse resimde göz bebeği yok sayılır.
//   2. Eşik: en karanlık nokta ile resmin ortalaması arasında, karanlık taraftan %40.
//   3. En karanlık noktanın satırından başlanır; eşikten karanlık noktalar sağa sola doğru
//      toplanır. Sonra bir üst satıra geçilir, üstteki satırın karanlık parçası alttakinin
//      altında kalan yerden başlar. Aşağı doğru da aynısı yapılır. Böylece göz bebeği satır
//      satır bulunur. Göz bebeğinin içindeki parlak noktalar (LED'lerin göze yansıması)
//      satırın ortasında kaldığı için sorun olmaz.
//   4. Çap: lekenin en geniş satırı. Göz kapağı göz bebeğinin üstünü örtse de en geniş
//      satır (ortası) görünür. Kenar piksel içinde bulunur: eşiğin, kenardaki koyu nokta
//      ile yanındaki açık noktanın arasında nereye düştüğüne bakılır. Böylece çap bir
//      pikselden ince ölçülür; zayıf tepkiyle tepkisizliği ayırmak için bu gerekli.
//   5. Leke çok küçükse, resmin kenarına değiyorsa ya da yuvarlak değilse (ör. kirpiğe
//      bağlandı) bu resimde göz bebeği "bulunamadı" sayılır.
//
// Tepki (IsikTepkisi): çap pikselden milimetreye çevrilir (pikselMm, modül bir cetvele
// tutularak ölçülür). Kaynak: 470 sağlıklı yetişkinde göz bebeği ışıkta ortalama %35
// küçülüyor (en az %23), küçülme ışıktan ortalama 0,23 saniye sonra başlıyor, ortalama hız
// saniyede 2,74 ± 0,68 mm (Rattan ve ark., Indian Journal of Ophthalmology, 2024, NPi-200
// cihazıyla; doi.org/10.4103/IJO.IJO_953_23). Küçülme ışıktan yaklaşık 0,8 saniye sonra en çoğa varıyor.
//   - Önce: ışıktan önceki 1 saniyenin ortanca çapı.
//   - Sonra: ışıktan 0,7-0,9 saniye sonraki resimlerin ortanca çapı.
//   - Küçülme = (önce - sonra) / önce.
//   - Hız = (önce - sonra) / 0,6 saniye. 0,6 saniye, küçülmenin ortalama başlama anından
//     (0,2 sn) bakılan ana (0,8 sn) kadar geçen süre; böylece kaynaktaki hıza denk düşer.
// Karar:
//   - Küçülme %5'ten az: Yok. Bundan küçük değişim kameranın ölçüm payı içinde kalır.
//     (Proje kararı: kaynakta yok, mankenle denenecek.) Ölçüm payı yüzünden sınırda kalan
//     bir göz "Zayıf" çıkabilir; bu daha güvenli taraf, çünkü "Yok" morun şartlarından biri.
//   - Hız saniyede 0,8 mm'den az: Zayıf (kırmızı). Shoyombo ve ark. (Scientific Reports,
//     2018; nature.com/articles/s41598-018-25477-7) 0,8 mm/sn'den yavaş küçülmeyi anormal
//     sayıyor.
//   - Hız saniyede 1,4 mm'den az: Gecikmeli (sarı). Sağlıklıların ortalamasının iki standart
//     sapma altı (2,74 - 2 × 0,68 = 1,38); sağlıklıların yaklaşık %97'si bundan hızlı.
//   - Yoksa Normal.
//   - Ölçüm güvenilir değilse Bilinmiyor; merkez bunu yok sayar, personel yeniden ölçer:
//     ışıktan önce 5'ten az resimde ya da 0,7-0,9 saniyede 2'den az resimde göz bebeği
//     bulunduysa (göz kırpıldı, modül kaydı), ışıktan önceki ilk ve ikinci yarım saniyenin
//     çapı %15'ten çok farklıysa (göz ya da modül oynadı) ya da çap 1-10 mm dışındaysa
//     (pikselMm yanlış ya da resimdeki göz değil).
// Bilinmeyen: modül ışık yandıktan sonra gözden uzaklaşırsa göz bebeği küçülmüş görünür.
// Gözlükteki ışık geçirmez lastik bunu önler; mankenle denenecek (açık konu).
// Ortam ışığı göz bebeğini önceden küçültür, küçülmeyi azaltır. Gözlükte kameranın
// çevresinde göze oturan, ışık geçirmeyen bir lastik olmalı (donanim/README.md). Sınırlar
// GozAyarlari'nda; donanımla denenecek.

#pragma once

#include <cstdint>

#include "triyaj.h"  // GozTepkisi

struct GozAyarlari {
  float pikselMm = 8;         // göz modülün önündeyken 1 mm kaç piksel (cetvelle ölçülür)
  float esikOrani = 0.4f;     // eşik: en karanlık noktadan resmin ortalamasına giden yolun oranı
  int enAzFark = 30;          // göz bebeği resmin ortalamasından en az bu kadar koyu
  int enAzAlan = 20;          // göz bebeği en az bu kadar piksel
  float enAzDolgunluk = 0.6f;  // lekenin alanı, çerçevesine sığan elipsin alanının en az bu oranı
  float yokKuculme = 0.05f;   // bundan az küçülme: tepki yok
  float zayifHiz = 0.8f;      // mm/sn; bundan yavaş: zayıf
  float gecikmeliHiz = 1.4f;  // mm/sn; bundan yavaş: gecikmeli
  float enCokOynama = 0.15f;  // ışıktan önceki iki yarım saniyenin çapı en çok bu oranda farklı
};

// Bir resimde bulunan göz bebeği.
struct GozBebegi {
  bool bulundu = false;
  float cap = 0;  // piksel: lekenin en geniş satırı (piksel içinde)
  int x = 0;      // lekenin ortası (bilgi için)
  int y = 0;
  int fark = 0;   // resmin ortalaması ile en karanlık yer arasındaki fark (kamera ayarı için)
};

// resim: gri tonlu, satır satır (en × boy bayt; 0 siyah, 255 beyaz).
GozBebegi gozBebegiBul(const uint8_t resim[], int en, int boy,
                       const GozAyarlari& ayar = GozAyarlari{});

class IsikTepkisi {
 public:
  explicit IsikTepkisi(const GozAyarlari& ayar = GozAyarlari{});

  void basla();  // yeni ölçüm: eski resimler silinir

  // Bir resim. ms: beyaz ışık yandıktan bu yana geçen süre (ışıktan önce eksi).
  // capPiksel: göz bebeğinin çapı; bulunamadıysa -1.
  void ekle(int32_t ms, float capPiksel);

  GozTepkisi sonuc() const;

  // Bilgi için (seri ekrana yazılır); hesaplanamazsa -1.
  float onceMm() const;   // ışıktan önceki çap
  float sonraMm() const;  // ışıktan 0,8 saniye sonraki çap
  float hiz() const;      // mm/sn

  static constexpr int kEnFazlaResim = 120;

 private:
  // ms aralığındaki bulunmuş çapların ortancası; en az enAz resim yoksa -1.
  float ortanca(int32_t basMs, int32_t sonMs, int enAz) const;

  GozAyarlari ayar_;
  int32_t ms_[kEnFazlaResim];
  float cap_[kEnFazlaResim];
  int adet_ = 0;
};
