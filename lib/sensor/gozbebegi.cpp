#include "gozbebegi.h"

namespace {

// Bir satırda bas ile son arasındaki ilk ve son karanlık noktayı bulur, sonra karanlık
// devam ettikçe sola ve sağa uzatır. Karanlık nokta yoksa false.
bool satirParcasi(const uint8_t satir[], int en, int bas, int son, int esik, int& sol,
                  int& sag) {
  int i = bas;
  while (i <= son && satir[i] > esik) ++i;
  if (i > son) return false;
  int j = son;
  while (satir[j] > esik) --j;
  while (i > 0 && satir[i - 1] <= esik) --i;
  while (j < en - 1 && satir[j + 1] <= esik) ++j;
  sol = i;
  sag = j;
  return true;
}

// Satırdaki karanlık parçanın genişliği, piksel içinde: her iki kenarda eşiğin, içteki koyu
// nokta ile dıştaki açık noktanın arasında nereye düştüğüne bakılır (ör. ortalarına).
float satirGenisligi(const uint8_t satir[], int en, int sol, int sag, int esik) {
  float solKenar = sol - 0.5f;
  float sagKenar = sag + 0.5f;
  if (sol > 0 && satir[sol - 1] > satir[sol]) {
    solKenar = (sol - 1) + static_cast<float>(satir[sol - 1] - esik) / (satir[sol - 1] - satir[sol]);
  }
  if (sag < en - 1 && satir[sag + 1] > satir[sag]) {
    sagKenar = sag + static_cast<float>(esik - satir[sag]) / (satir[sag + 1] - satir[sag]);
  }
  return sagKenar - solKenar;
}

}  // namespace

GozBebegi gozBebegiBul(const uint8_t resim[], int en, int boy, const GozAyarlari& ayar) {
  GozBebegi g;
  if (en < 20 || boy < 20) return g;

  // 1. Resmin ortalaması ve resmin ortasında (kenarlardan beşte bir içeride) en karanlık
  //    nokta. Köşeler kızılötesinde koyu çıkabilir; bu yüzden orada aranmaz.
  long toplam = 0;
  for (int i = 0; i < en * boy; ++i) toplam += resim[i];
  const int ortalama = static_cast<int>(toplam / (en * boy));

  int enKaranlik = 255 * 25 + 1;  // 5 × 5 noktanın toplamı
  int kx = 0;
  int ky = 0;
  for (int y = boy / 5; y < boy - boy / 5; ++y) {
    for (int x = en / 5; x < en - en / 5; ++x) {
      int t = 0;
      for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) t += resim[(y + dy) * en + x + dx];
      }
      if (t < enKaranlik) {
        enKaranlik = t;
        kx = x;
        ky = y;
      }
    }
  }
  const int karanlik = enKaranlik / 25;
  g.fark = ortalama - karanlik;
  if (g.fark < ayar.enAzFark) return g;  // resimde koyu leke yok

  // 2. Eşik: en karanlık noktadan resmin ortalamasına doğru esikOrani kadar.
  const int esik = karanlik + static_cast<int>(ayar.esikOrani * (ortalama - karanlik));

  // 3. Lekeyi en karanlık noktanın satırından başlayıp önce yukarı, sonra aşağı satır satır
  //    izle. Her satırın karanlık parçası bir önceki satırın parçasının hizasında aranır.
  int sol = 0;
  int sag = 0;
  if (!satirParcasi(&resim[ky * en], en, kx, kx, esik, sol, sag)) return g;
  int alan = sag - sol + 1;
  float enGenis = satirGenisligi(&resim[ky * en], en, sol, sag, esik);
  int enSol = sol;
  int enSag = sag;
  int ust = ky;
  int alt = ky;
  bool kenaraDegdi = (sol == 0 || sag == en - 1);

  for (int yon = -1; yon <= 1; yon += 2) {  // -1 yukarı, 1 aşağı
    int oncekiSol = sol;
    int oncekiSag = sag;
    for (int y = ky + yon;; y += yon) {
      if (y < 0 || y >= boy) {  // leke resmin üstüne ya da altına kadar gitti
        kenaraDegdi = true;
        break;
      }
      int yeniSol = 0;
      int yeniSag = 0;
      if (!satirParcasi(&resim[y * en], en, oncekiSol, oncekiSag, esik, yeniSol, yeniSag)) {
        break;  // bu satırda karanlık yok: lekenin ucu
      }
      alan += yeniSag - yeniSol + 1;
      const float genislik = satirGenisligi(&resim[y * en], en, yeniSol, yeniSag, esik);
      if (genislik > enGenis) enGenis = genislik;
      if (yeniSol < enSol) enSol = yeniSol;
      if (yeniSag > enSag) enSag = yeniSag;
      if (y < ust) ust = y;
      if (y > alt) alt = y;
      if (yeniSol == 0 || yeniSag == en - 1) kenaraDegdi = true;
      oncekiSol = yeniSol;
      oncekiSag = yeniSag;
    }
  }

  // 4. Denetim: kenara değen, çok küçük ya da yuvarlak olmayan leke göz bebeği sayılmaz.
  //    Yuvarlak: alanı, en geniş satırı ve satır sayısı kadar bir elipsin alanına yakın.
  if (kenaraDegdi || alan < ayar.enAzAlan) return g;
  const float elips = 3.14159f / 4 * enGenis * (alt - ust + 1);
  if (alan < ayar.enAzDolgunluk * elips) return g;

  g.bulundu = true;
  g.cap = enGenis;
  g.x = (enSol + enSag) / 2;
  g.y = (ust + alt) / 2;
  return g;
}

IsikTepkisi::IsikTepkisi(const GozAyarlari& ayar) : ayar_(ayar) {}

void IsikTepkisi::basla() { adet_ = 0; }

void IsikTepkisi::ekle(int32_t ms, float capPiksel) {
  if (adet_ >= kEnFazlaResim) return;  // ölçüm bundan uzun sürmez; fazlası yok sayılır
  ms_[adet_] = ms;
  cap_[adet_] = capPiksel;
  ++adet_;
}

float IsikTepkisi::ortanca(int32_t basMs, int32_t sonMs, int enAz) const {
  // Aralıktaki bulunmuş çapları sıralı olarak bir diziye koy (araya sokarak sıralama).
  float sirali[kEnFazlaResim];
  int n = 0;
  for (int i = 0; i < adet_; ++i) {
    if (ms_[i] < basMs || ms_[i] > sonMs || cap_[i] <= 0) continue;
    int j = n;
    while (j > 0 && sirali[j - 1] > cap_[i]) {
      sirali[j] = sirali[j - 1];
      --j;
    }
    sirali[j] = cap_[i];
    ++n;
  }
  if (n < enAz || n == 0) return -1;
  if (n % 2 == 1) return sirali[n / 2];
  return (sirali[n / 2 - 1] + sirali[n / 2]) / 2;
}

float IsikTepkisi::onceMm() const {
  const float once = ortanca(-1000, -1, 5);
  return once < 0 ? -1 : once / ayar_.pikselMm;
}

float IsikTepkisi::sonraMm() const {
  const float sonra = ortanca(700, 900, 2);
  return sonra < 0 ? -1 : sonra / ayar_.pikselMm;
}

float IsikTepkisi::hiz() const {
  const float once = onceMm();
  const float sonra = sonraMm();
  if (once < 0 || sonra < 0) return -1;
  return (once - sonra) / 0.6f;
}

GozTepkisi IsikTepkisi::sonuc() const {
  const float once = onceMm();
  const float sonra = sonraMm();
  if (once < 0 || sonra < 0) return GozTepkisi::Bilinmiyor;  // yeterli resim yok

  // Işıktan önceki ilk ve ikinci yarım saniye: çap çok farklıysa göz ya da modül oynadı.
  const float ilkYari = ortanca(-1000, -501, 3);
  const float ikinciYari = ortanca(-500, -1, 3);
  if (ilkYari < 0 || ikinciYari < 0) return GozTepkisi::Bilinmiyor;
  const float fark = ilkYari > ikinciYari ? ilkYari - ikinciYari : ikinciYari - ilkYari;
  if (fark > ayar_.enCokOynama * (ilkYari + ikinciYari) / 2) return GozTepkisi::Bilinmiyor;

  if (once < 1 || once > 10) return GozTepkisi::Bilinmiyor;  // göz bebeği 1-10 mm olur

  const float kuculme = (once - sonra) / once;
  if (kuculme < ayar_.yokKuculme) return GozTepkisi::Yok;
  const float h = (once - sonra) / 0.6f;
  if (h < ayar_.zayifHiz) return GozTepkisi::Zayif;
  if (h < ayar_.gecikmeliHiz) return GozTepkisi::Gecikmeli;
  return GozTepkisi::Normal;
}
