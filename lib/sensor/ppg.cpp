// Nabız sensörünün ham değerlerinden bilekliğin okuması. Açıklama ppg.h dosyasının başında.

#include "ppg.h"

#include <cmath>

namespace {

// d[bas] ile d[bas + adet - 1] arasının ortalaması.
float ortalama(const float d[], int bas, int adet) {
  double toplam = 0;
  for (int i = bas; i < bas + adet; ++i) toplam += d[i];
  return static_cast<float>(toplam / adet);
}

// Ham değerlerden nabız dalgası: önce her örnekten çevresindeki 1 saniyenin ortalaması
// çıkarılır (yavaş değişim gider), sonra 0,1 saniyelik ortalama alınır (gürültü gider).
// Pencerenin iki ucunda ortalama alınamayan örnekler atılır. Döner: dalganın örnek sayısı.
int suz(const float ham[], int adet, int ornekHz, float dalga[]) {
  const int y1 = ornekHz / 2;             // 1 saniyenin yarısı
  const int y2 = ornekHz / 20;            // 0,1 saniyenin yarısı
  int n = 0;
  for (int i = y1; i < adet - y1; ++i) {  // yavaş değişim gider
    dalga[n] = ham[i] - ortalama(ham, i - y1, 2 * y1 + 1);
    ++n;
  }
  int m = 0;
  for (int i = y2; i < n - y2; ++i) {     // gürültü gider (yerinde: m hep i'den küçük)
    dalga[m] = ortalama(dalga, i - y2, 2 * y2 + 1);
    ++m;
  }
  return m;
}

// Dalganın etkin büyüklüğü (karelerinin ortalamasının karekökü).
float etkin(const float d[], int adet) {
  double toplam = 0;
  for (int i = 0; i < adet; ++i) toplam += static_cast<double>(d[i]) * d[i];
  return static_cast<float>(std::sqrt(toplam / adet));
}

// Dalga, kaydirma örnek kaydırılmış hâline ne kadar benziyor: -1 ile 1 arası (öz ilişki).
float benzerlik(const float d[], int adet, int kaydirma) {
  double carpim = 0, a = 0, b = 0;
  for (int i = 0; i + kaydirma < adet; ++i) {
    carpim += static_cast<double>(d[i]) * d[i + kaydirma];
    a += static_cast<double>(d[i]) * d[i];
    b += static_cast<double>(d[i + kaydirma]) * d[i + kaydirma];
  }
  if (a <= 0 || b <= 0) return 0;
  return static_cast<float>(carpim / std::sqrt(a * b));
}

}  // namespace

Ppg::Ppg(const PpgAyarlari& ayar) : ayar_(ayar) {}

void Ppg::ornekEkle(uint32_t kirmizi, uint32_t kizilotesi) {
  kirmizi_[yaz_] = static_cast<float>(kirmizi);
  kizilotesi_[yaz_] = static_cast<float>(kizilotesi);
  yaz_ = (yaz_ + 1) % kEnFazlaOrnek;
  if (adet_ < kEnFazlaOrnek) ++adet_;
}

BileklikOkuma Ppg::okuma() {
  BileklikOkuma o;
  const int hz = ayar_.ornekHz;
  int n = hz * ayar_.pencereSn;  // pencerenin örnek sayısı
  if (n > kEnFazlaOrnek) n = kEnFazlaOrnek;
  int m = n;
  if (adet_ < m) m = adet_;
  if (m == 0) return o;  // hiç örnek yok: temas yok

  // Pencerenin örnekleri eskiden yeniye.
  for (int i = 0; i < m; ++i) {
    const int j = (yaz_ - m + i + kEnFazlaOrnek) % kEnFazlaOrnek;
    pencereKirmizi_[i] = kirmizi_[j];
    pencereKizilotesi_[i] = kizilotesi_[j];
  }

  // Temas: son saniyedeki kızılötesi ışık.
  int son = hz;
  if (son > m) son = m;
  const float sonIsik = ortalama(pencereKizilotesi_, m - son, son);
  if (sonIsik < ayar_.temasAlt) return o;
  o.temas = true;

  // Pencere dolmadı (sensör yeni takıldı): henüz karar yok.
  if (m < n) {
    o.kipirdama = true;
    return o;
  }

  // Ortalama ışık pencerede çok değiştiyse kıpırdama.
  const float isik = ortalama(pencereKizilotesi_, 0, n);
  const float ilkIsik = ortalama(pencereKizilotesi_, 0, hz);
  if (std::fabs(sonIsik - ilkIsik) / isik * 100 > ayar_.isikDegisimi) {
    o.kipirdama = true;
    return o;
  }

  // Nabız dalgası ve büyüklüğü (ortalama ışığın yüzdesi).
  const int d = suz(pencereKizilotesi_, n, hz, dalgaKizilotesi_);
  const float dalga = etkin(dalgaKizilotesi_, d);
  const float dalgaYuzde = dalga / isik * 100;
  if (dalgaYuzde > ayar_.dalgaUst) {
    o.kipirdama = true;
    return o;
  }
  if (dalgaYuzde < ayar_.dalgaAlt) return o;  // deriye değiyor, nabız dalgası yok

  // Dalga kendini kaç örnekte bir tekrar ediyor? Aranan nabız aralığındaki her kaydırma
  // denenir.
  const int enKisa = hz * 60 / ayar_.nabizUst;
  int enUzun = hz * 60 / ayar_.nabizAlt;
  if (enUzun > d / 2) enUzun = d / 2;
  for (int k = enKisa - 1; k <= enUzun + 1; ++k) {
    benzerlikler_[k] = benzerlik(dalgaKizilotesi_, d, k);
  }
  float enCok = 0;
  for (int k = enKisa; k <= enUzun; ++k) {
    if (benzerlikler_[k] > enCok) enCok = benzerlikler_[k];
  }
  // Düzenli dalga iki, üç atım kaydırınca da benzer. Asıl atım arası, en çok benzeyene yakın
  // (en az %60'ı) olan ilk tepedir. Bilgisayardaki taramada (3780 gürültülü sinyal) %70'le
  // 3 yanlış nabız (gerçeğin yarısı) çıktı, %60'la hiç çıkmadı.
  int enIyi = enKisa;
  for (int k = enKisa; k <= enUzun; ++k) {
    const float b = benzerlikler_[k];
    if (b >= 0.6f * enCok && b >= benzerlikler_[k - 1] && b >= benzerlikler_[k + 1]) {
      enIyi = k;
      break;
    }
  }
  const float enIyiBenzerlik = benzerlikler_[enIyi];
  int kalite = static_cast<int>(std::lround(enIyiBenzerlik * 100));
  if (kalite < 0) kalite = 0;
  o.kalite = kalite;
  if (kalite < ayar_.kaliteAlt) {  // dalga var ama düzensiz: sinyal bozuk
    o.kipirdama = true;
    return o;
  }

  // Atım arası, örnek arası süreden daha ince: komşu kaydırmaların benzerliğinden
  // tepe noktası kestirilir (parabol).
  float atimArasi = static_cast<float>(enIyi);
  const float a = benzerlikler_[enIyi - 1];
  const float b = enIyiBenzerlik;
  const float c = benzerlikler_[enIyi + 1];
  const float payda = a - 2 * b + c;
  if (payda < 0) atimArasi += 0.5f * (a - c) / payda;
  o.nabiz = static_cast<int>(std::lround(60.0f * hz / atimArasi));

  // Oksijen: kırmızı ve kızılötesi dalganın oranı.
  const float kirmiziIsik = ortalama(pencereKirmizi_, 0, n);
  const int dk = suz(pencereKirmizi_, n, hz, dalgaKirmizi_);
  const float kirmiziDalga = etkin(dalgaKirmizi_, dk);
  if (kirmiziIsik > 0 && dalga > 0) {
    const float oran = (kirmiziDalga / kirmiziIsik) / (dalga / isik);
    int spo2 = static_cast<int>(std::lround(110 - 25 * oran));
    if (spo2 > 100) spo2 = 100;
    if (spo2 >= 50) o.spo2 = spo2;
  }
  return o;
}
