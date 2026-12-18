#include "ekran.h"

#include <SDL_ttf.h>

#include <cmath>
#include <cstdio>

#include "kayit.h"
#include "kol.h"  // qrResmiYap, kQrYenilemeMs, kQrKapanmaMs: personel bilekliğindeki QR ile aynı
#include "qrcodegen.h"
#include "sira.h"  // kullanimda

namespace {

constexpr int kEn = kMerkezEn;
constexpr int kBoy = kMerkezBoy;
constexpr int kBaslikBoy = 64;      // üst bant
constexpr int kAltDugmeUst = 510;   // alttaki düğme
constexpr int kAltDugmeBoy = 82;
constexpr int kSolEn = 280;         // tablonun solu: renk sayıları, sıradaki kazazede, QR düğmesi
constexpr int kSatirUst = 94;       // tablonun ilk satırı
constexpr int kSatirBoy = 50;       // 10 kazazede sığar
constexpr int kYeniOlayX = 850;     // tablonun sağ üstündeki "Yeni olay" düğmesi
constexpr int kGrafikX0 = 380;      // kazazede sayfasında grafiklerin sol ve sağ kenarı
constexpr int kGrafikX1 = 1000;
constexpr int kQrDugmeX = 720;      // kazazede sayfasının sağ altındaki "ATT için QR" düğmesi
constexpr int kEvetX = 212;         // "Evet" düğmesinin sol kenarı; düğme ortada
constexpr int kEvetUst = 350;       // "Emin misiniz?" sayfasının "Evet" düğmesi
constexpr int kEvetBoy = 80;
constexpr int kEskiUst = 76;        // eski olaylar listesinin ilk satırı
constexpr int kEskiBoy = 70;
constexpr int kEskiSatir = 6;       // bir yapraktaki olay sayısı

// Yazı boyları (piksel) ve her boyun normal ve kalın yazı tipi.
constexpr int kBoySayisi = 6;
const int kBoylar[kBoySayisi] = {18, 20, 24, 28, 36, 44};
TTF_Font* yaziTipi[2][kBoySayisi] = {};  // [0 normal, 1 kalın][boy]

SDL_Renderer* r = nullptr;  // ekraniCiz verir

const SDL_Color kZemin = {18, 18, 22, 255};
const SDL_Color kKoyu = {48, 48, 56, 255};
const SDL_Color kGrafikZemini = {32, 32, 38, 255};
const SDL_Color kBeyaz = {255, 255, 255, 255};
const SDL_Color kSiyah = {0, 0, 0, 255};
const SDL_Color kGri = {150, 150, 160, 255};
const SDL_Color kTuruncu = {255, 160, 40, 255};
const SDL_Color kYesilYazi = {70, 205, 105, 255};
const SDL_Color kMavi = {110, 180, 255, 255};
const SDL_Color kNormalBant = {50, 58, 70, 255};  // grafikte normal aralık
const SDL_Color kIzgara = {64, 64, 74, 255};
const SDL_Color kKritikCizgi = {200, 60, 60, 255};  // grafikte kritik sınır

// QR sayfasının metni ve resmi; dakikada bir yeniden hazırlanır.
char qrYazi[kQrEnFazlaBayt + 1];
uint8_t qrResim[kQrResimBayt];
bool qrVar = false;
int qrKazazede = -2;  // resmin kimin için hazırlandığı; -2 = yeniden hazırlanmalı
uint32_t qrMs = 0;
bool ornekVeri = false;  // deneme modu: QR'ın ilk satırında da yazar

// Eski olaylar listesinin bir satırı.
struct EskiOlay {
  int no = 0;
  bool okundu = false;  // dosya sağlam ve bu kitin
  int kazazede = 0;
  int renkler[5] = {};  // sonRenk'e göre sayılar, kRenkler sırasıyla
  int dakika = 0;       // kaydın süresi
};

// Arşivden okunanlar: sayfa açılınca bir kez okunur, her çizimde değil.
int eskiNolar[kArsivEnFazla];
int eskiAdet = 0;
EskiOlay eskiOlaylar[kEskiSatir];
int eskiSatirAdet = 0;
Kazazede eskiKit[kKitBoyu];  // en son okunan eski olay
uint32_t eskiSonMs = 0;      // o olayın bilinen son dakikası

const Renk kRenkler[5] = {Renk::Kirmizi, Renk::Sari, Renk::Yesil, Renk::Mor, Renk::Belirsiz};

SDL_Color renkRengi(Renk k) {
  switch (k) {
    case Renk::Kirmizi: return {215, 35, 35, 255};
    case Renk::Sari: return {240, 200, 0, 255};
    case Renk::Yesil: return {30, 165, 70, 255};
    case Renk::Mor: return {130, 40, 160, 255};
    default: return {120, 120, 128, 255};
  }
}

// Renkli zeminde okunan yazı rengi (bileklikteki gibi).
SDL_Color yaziRengi(Renk k) { return (k == Renk::Kirmizi || k == Renk::Mor) ? kBeyaz : kSiyah; }

const char* renkAdi(Renk k) {
  switch (k) {
    case Renk::Kirmizi: return "KIRMIZI";
    case Renk::Sari: return "SARI";
    case Renk::Yesil: return "YEŞİL";
    case Renk::Mor: return "MOR";
    default: return "BELİRSİZ";
  }
}

const char* gozAdi(GozTepkisi g) {
  switch (g) {
    case GozTepkisi::Normal: return "Normal";
    case GozTepkisi::Gecikmeli: return "Gecikmeli";
    case GozTepkisi::Zayif: return "Zayıf";
    case GozTepkisi::Yok: return "Yok";
    default: return "-";
  }
}

const char* yasAdi(Yas y) {
  switch (y) {
    case Yas::Cocuk: return "Çocuk";
    case Yas::Bebek: return "Bebek";
    default: return "Yetişkin";
  }
}

const char* adimAdi(Adim a) {
  switch (a) {
    case Adim::Solunum: return "nefes";
    case Adim::SolunumHizi: return "nefes hızı";
    case Adim::SolunumDuzeni: return "nefes düzeni";
    case Adim::Dolasim: return "nabız";
    case Adim::Goz: return "göz tepkisi";
    default: return "-";
  }
}

// Kontroller (göz, sensör) siradakiKutusu'nda yazılır.
const char* sebepAdi(Sebep s) {
  switch (s) {
    case Sebep::NefesDurdu: return "nefesi durdu";
    case Sebep::NabizDurdu: return "nabzı durdu";
    case Sebep::Kotulesti: return "rengi değişti";
    case Sebep::NefesDondu: return "nefesi geri geldi";
    case Sebep::IlkBakis: return "ilk bakış yapılmadı";
    default: return "yeni kazazede";
  }
}

const char* sensorAdi(SensorDurumu d) {
  switch (d) {
    case SensorDurumu::Okuyor: return "okuyor";
    case SensorDurumu::Gecerli: return "çalışıyor";
    case SensorDurumu::Kararsiz: return "kıpırdıyor";
    case SensorDurumu::TemasYok: return "yerinde değil";
    case SensorDurumu::Kayip: return "haber gelmiyor";
    default: return "takılı değil";
  }
}

bool sorunVar(SensorDurumu d) { return d != SensorDurumu::Okuyor && d != SensorDurumu::Gecerli; }

void kutu(int x, int y, int en, int boy, SDL_Color c) {
  SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
  SDL_Rect k = {x, y, en, boy};
  SDL_RenderFillRect(r, &k);
}

// Bir piksel. doluluk 0 ile 1 arası: kenar pikselleri yarı saydam çizilir, çizgiler ve
// köşeler pürüzsüz görünür.
void nokta(int x, int y, float doluluk, SDL_Color c) {
  if (doluluk <= 0) return;
  if (doluluk > 1) doluluk = 1;
  SDL_SetRenderDrawColor(r, c.r, c.g, c.b, static_cast<uint8_t>(255 * doluluk));
  SDL_RenderDrawPoint(r, x, y);
}

// Köşeleri yuvarlak dolu kutu.
void yuvarlakKutu(int x, int y, int en, int boy, SDL_Color c) {
  const int yc = 8;  // köşenin yarıçapı
  kutu(x + yc, y, en - 2 * yc, boy, c);
  kutu(x, y + yc, yc, boy - 2 * yc, c);
  kutu(x + en - yc, y + yc, yc, boy - 2 * yc, c);
  for (int j = 0; j < yc; ++j) {
    for (int i = 0; i < yc; ++i) {
      const float a = yc - i - 0.5f;  // köşe dairesinin ortasına uzaklık
      const float b = yc - j - 0.5f;
      const float doluluk = yc + 0.5f - std::sqrt(a * a + b * b);
      nokta(x + i, y + j, doluluk, c);
      nokta(x + en - 1 - i, y + j, doluluk, c);
      nokta(x + i, y + boy - 1 - j, doluluk, c);
      nokta(x + en - 1 - i, y + boy - 1 - j, doluluk, c);
    }
  }
}

// Grafiğin çizgisi, 3 piksel kalın; soldan sağa (x1 < x2) sütun sütun çizilir.
void cizgi(int x1, int y1, int x2, int y2, SDL_Color c) {
  if (x2 <= x1) return;
  const float egim = static_cast<float>(y2 - y1) / (x2 - x1);
  const float yari = 1.5f * std::sqrt(1 + egim * egim);  // dik çizgi de aynı kalınlıkta
  for (int x = x1; x < x2; ++x) {
    const float orta = y1 + egim * (x - x1);
    const int bas = static_cast<int>(orta - yari) - 1;
    const int son = static_cast<int>(orta + yari) + 1;
    for (int y = bas; y <= son; ++y) nokta(x, y, yari + 0.5f - std::fabs(y - orta), c);
  }
}

// Dolu daire.
void daire(int x, int y, int yaricap, SDL_Color c) {
  for (int j = -yaricap; j <= yaricap; ++j) {
    for (int i = -yaricap; i <= yaricap; ++i) {
      const float uzaklik = std::sqrt(static_cast<float>(i * i + j * j));
      nokta(x + i, y + j, yaricap + 0.5f - uzaklik, c);
    }
  }
}

// Yazı. y: yazının üstü. hiza: 0 x'ten başlar, 1 x ortasında, 2 x'te biter. Döner: yazının eni.
int yaz(int x, int y, int boy, bool kalin, SDL_Color c, const char* s, int hiza = 0) {
  if (s[0] == '\0') return 0;
  int sec = 0;  // boy listede yoksa ondan küçük en büyük boy
  for (int i = 0; i < kBoySayisi; ++i) {
    if (kBoylar[i] <= boy) sec = i;
  }
  SDL_Surface* yuzey = TTF_RenderUTF8_Blended(yaziTipi[kalin ? 1 : 0][sec], s, c);
  if (yuzey == nullptr) return 0;
  SDL_Texture* doku = SDL_CreateTextureFromSurface(r, yuzey);
  SDL_Rect yer = {x, y, yuzey->w, yuzey->h};
  if (hiza == 1) yer.x = x - yuzey->w / 2;
  if (hiza == 2) yer.x = x - yuzey->w;
  SDL_RenderCopy(r, doku, nullptr, &yer);
  SDL_DestroyTexture(doku);
  SDL_FreeSurface(yuzey);
  return yer.w;
}

// Kullanımdaki bileklikler, sırayla. Döner: adet.
int kullanilanlar(const Canta& canta, uint32_t simdiMs, int liste[kKitBoyu]) {
  int n = 0;
  for (int i = 0; i < kKitBoyu; ++i) {
    if (kullanimda(canta.kit()[i], simdiMs)) {
      liste[n] = i;
      ++n;
    }
  }
  return n;
}

void nabizYazisi(const Canta& canta, int k, uint32_t simdiMs, char* s, int boyut) {
  const int nabiz = canta.kit()[k].bileklik.nabiz(simdiMs);
  if (nabiz > 0) std::snprintf(s, boyut, "%d", nabiz);
  else if (canta.kit()[k].bileklik.nabizVar(simdiMs) == Cevap::Hayir) std::snprintf(s, boyut, "yok");
  else std::snprintf(s, boyut, "-");
}

void nefesYazisi(const Degerler& d, char* s, int boyut) {
  if (d.nefesAliyor == Cevap::Hayir) std::snprintf(s, boyut, "yok");
  else if (d.nefesHizi > 0) std::snprintf(s, boyut, "%d", d.nefesHizi);
  else std::snprintf(s, boyut, "-");
}

void oksijenYazisi(const Degerler& d, char* s, int boyut) {
  if (d.spo2 > 0) std::snprintf(s, boyut, "%%%d", d.spo2);
  else std::snprintf(s, boyut, "-");
}

// Son bakıştan beri geçen dakika; hiç bakılmadıysa -1.
int sonBakisDk(const Kazazede& h, uint32_t simdiMs) {
  if (!h.olculdu) return -1;
  return farkMs(simdiMs, h.sonZiyaretMs) / 60000;
}

// Tablonun son sütunu: kazazedede neye, ne zaman bakılacak (ör. "Göz · 3 dk sonra": göz
// modülü 3 dakika sonra kendiliğinden ölçer, personel gitmez).
// Kötüleşmede ne olduğu yazar ("Nefesi durdu"): hemen gidilir.
// Döner: şimdi bakılmalı mı.
bool kontrolYazisi(const Canta& canta, const EkranBilgisi& e, int k, uint32_t simdiMs, char* s,
                   int boyut) {
  const Kazazede& h = canta.kit()[k];
  if (k == e.ziyaretKazazede && e.ekran != Ekran::Bitti) {
    std::snprintf(s, boyut, "Bakılıyor");
    return false;
  }
  SiraOgesi sira[2];
  const bool simdi = siraHazirla(&h, 1, false, simdiMs, sira) > 0;  // yalnız bu kazazede
  if (simdi && e.siraVar) {
    switch (sira[0].sebep) {
      case Sebep::NefesDurdu: std::snprintf(s, boyut, "Nefesi durdu"); break;
      case Sebep::NabizDurdu: std::snprintf(s, boyut, "Nabzı durdu"); break;
      case Sebep::Kotulesti: std::snprintf(s, boyut, "Rengi değişti"); break;
      case Sebep::NefesDondu: std::snprintf(s, boyut, "Nefesi geri geldi"); break;
      case Sebep::IlkBakis: std::snprintf(s, boyut, "İlk bakış · şimdi"); break;
      case Sebep::Sensor: std::snprintf(s, boyut, "Sensör · şimdi"); break;
      default: std::snprintf(s, boyut, "Göz ölçülemedi"); break;
    }
    return true;
  }
  const int32_t kalanMs = kalanSureMs(&h, 1, simdiMs);
  const int dk = (kalanMs + 59999) / 60000;  // yukarı yuvarlanır
  if (kalanMs < 0) std::snprintf(s, boyut, "Yok");  // mor: göz kontrolü yapılmaz
  else if (dk == 0 || simdi) std::snprintf(s, boyut, "Göz ölçülüyor");  // modül kendiliğinden
  else std::snprintf(s, boyut, "Göz · %d dk sonra", dk);
  return false;
}

void geriDugmesi(SDL_Color yazi) { yaz(20, 15, 28, true, yazi, "‹ Geri"); }

// --- Tablo ---

// Herkese (ya da yalnız kırmızılara) en az bir kez bakıldı mı?
bool hepsineBakildi(const Canta& canta, const int liste[], int n, uint32_t simdiMs,
                    bool yalnizKirmizi) {
  int sayi = 0;
  for (int i = 0; i < n; ++i) {
    if (yalnizKirmizi && canta.degerler(liste[i], simdiMs).renk != Renk::Kirmizi) continue;
    if (sonBakisDk(canta.kit()[liste[i]], simdiMs) < 0) return false;
    ++sayi;
  }
  return sayi > 0;
}

// Göz kontrolü en yakın olan kazazede ve kalan süre; yoksa -1. Personelin şu an yanında
// olduğu kazazede sayılmaz: onun gözü şimdi ölçülüyor.
int sonrakiKontrol(const Canta& canta, const EkranBilgisi& e, const int liste[], int n,
                   uint32_t simdiMs, int32_t& kalanMs) {
  int sonraki = -1;
  for (int i = 0; i < n; ++i) {
    const int k = liste[i];
    if (k == e.ziyaretKazazede && e.ekran != Ekran::Bitti) continue;
    const int32_t kalan = kalanSureMs(&canta.kit()[k], 1, simdiMs);  // yalnız bu kazazede
    if (kalan < 0) continue;  // mor ya da henüz bakılmadı
    if (sonraki < 0 || kalan < kalanMs) {
      sonraki = k;
      kalanMs = kalan;
    }
  }
  return sonraki;
}

// Sol taraftaki kutu: personel şimdi kime gitmeli? Üç hali var:
//   - Biri kötüleşti ya da ona hiç bakılmadı: "İLK GİDİLECEK", kazazedenin renginde büyük kutu.
//   - Yalnız kontrol gerekiyor (göz ölçülemedi, sensör): "SIRADAKİ KONTROL", koyu kutu. Yeşil biri
//     kırmızılardan önce gidilecek sanılmasın diye kırmızılara bakıldığı da yazar.
//   - Şu an gidilecek kimse yok: kaç kazazedeye bakıldığı, göz modüllerinden sıradaki
//     ölçümü kimin ve kaç dakika sonra yapacağı.
void siradakiKutusu(const Canta& canta, const EkranBilgisi& e, const int liste[], int n,
                    uint32_t simdiMs) {
  char s[48];
  const int orta = kSolEn / 2;
  Renk k = Renk::Belirsiz;
  if (e.siraVar && e.siraKazazede >= 0) k = canta.degerler(e.siraKazazede, simdiMs).renk;

  if (!e.siraVar) {
    yuvarlakKutu(8, 290, kSolEn - 16, 130, kGrafikZemini);
    yaz(orta, 298, 18, true, kGri, "ŞU AN GİDİLECEK YOK", 1);
    if (hepsineBakildi(canta, liste, n, simdiMs, false)) {
      std::snprintf(s, sizeof s, "✓ %d kazazedeye bakıldı", n);
      yaz(orta, 324, 18, true, kYesilYazi, s, 1);
    }
    int32_t kalanMs = 0;
    const int sonraki = sonrakiKontrol(canta, e, liste, n, simdiMs, kalanMs);
    if (sonraki >= 0) {
      const Renk renk = canta.degerler(sonraki, simdiMs).renk;
      yaz(orta + 2, 358, 18, false, kBeyaz, "Sıradaki", 2);
      yuvarlakKutu(orta + 10, 352, 70, 32, renkRengi(renk));
      std::snprintf(s, sizeof s, "H%02d", sonraki + 1);
      yaz(orta + 45, 356, 20, true, yaziRengi(renk), s, 1);
      const int dk = (kalanMs + 59999) / 60000;  // yukarı yuvarlanır
      if (dk > 0) std::snprintf(s, sizeof s, "%d dk sonra göz, otomatik", dk);
      else std::snprintf(s, sizeof s, "gözü ölçülüyor, otomatik");
      yaz(orta, 391, 18, false, kBeyaz, s, 1);
    }
    return;
  }

  if (e.sebep == Sebep::Goz || e.sebep == Sebep::Sensor) {
    yuvarlakKutu(8, 290, kSolEn - 16, 130, kGri);
    yuvarlakKutu(10, 292, kSolEn - 20, 126, kGrafikZemini);
    yaz(orta, 298, 18, true, kBeyaz, "SIRADAKİ KONTROL", 1);
    yuvarlakKutu(orta - 50, 323, 100, 38, renkRengi(k));
    std::snprintf(s, sizeof s, "H%02d", e.siraKazazede + 1);
    yaz(orta, 325, 28, true, yaziRengi(k), s, 1);
    yaz(orta, 366, 18, false, kBeyaz,
        e.sebep == Sebep::Sensor ? "sensörlerini kontrol et" : "gözü ölçülemedi", 1);
    if (k != Renk::Kirmizi && hepsineBakildi(canta, liste, n, simdiMs, true)) {
      yaz(orta, 391, 18, true, kYesilYazi, "✓ Kırmızılara bakıldı", 1);
    }
    return;
  }

  yuvarlakKutu(8, 290, kSolEn - 16, 130, kBeyaz);
  yuvarlakKutu(12, 294, kSolEn - 24, 122, renkRengi(k));
  const SDL_Color yazi = yaziRengi(k);
  yaz(orta, 302, 18, true, yazi, "İLK GİDİLECEK", 1);
  if (e.siraKazazede < 0) {
    yaz(orta, 340, 28, true, yazi, "Yeni kazazede", 1);
  } else {
    std::snprintf(s, sizeof s, "H%02d", e.siraKazazede + 1);
    yaz(orta, 324, 44, true, yazi, s, 1);
    yaz(orta, 384, 18, false, yazi, sebepAdi(e.sebep), 1);
  }
}

// Solda alt alta: her renkten kaç kazazede var (kRenkler sırasıyla).
void renkSayilariCiz(const int sayilar[5]) {
  char s[16];
  for (int j = 0; j < 5; ++j) {
    const int y = 72 + j * 42;
    yuvarlakKutu(8, y, kSolEn - 16, 38, renkRengi(kRenkler[j]));
    yaz(20, y + 7, 20, true, yaziRengi(kRenkler[j]), renkAdi(kRenkler[j]));
    std::snprintf(s, sizeof s, "%d", sayilar[j]);
    yaz(kSolEn - 22, y + 2, 28, true, yaziRengi(kRenkler[j]), s, 2);
  }
}

// Sol taraf: renklere göre kazazede sayısı, sıradaki kazazede, ziyaret, QR düğmesi.
void solTarafCiz(const Canta& canta, const int liste[], int n, uint32_t simdiMs) {
  char s[32];
  int sayilar[5] = {};
  for (int i = 0; i < n; ++i) {
    for (int j = 0; j < 5; ++j) {
      if (canta.degerler(liste[i], simdiMs).renk == kRenkler[j]) ++sayilar[j];
    }
  }
  renkSayilariCiz(sayilar);

  const EkranBilgisi e = canta.ekranBilgisi(simdiMs);
  siradakiKutusu(canta, e, liste, n, simdiMs);

  if (e.ziyaretKazazede >= 0 && e.ekran != Ekran::Bitti) {
    std::snprintf(s, sizeof s, "Personel şu an: H%02d", e.ziyaretKazazede + 1);
  } else if (e.siraVar && e.siraKazazede >= 0) {
    // Personel yürüyor olabilir; merkez onu ancak bilekliğin düğmesine basınca bilir.
    std::snprintf(s, sizeof s, "H%02d personeli bekliyor", e.siraKazazede + 1);
  } else if (e.siraVar) {
    std::snprintf(s, sizeof s, "Yeni kazazede bekliyor");
  } else {
    std::snprintf(s, sizeof s, "Personel boşta");
  }
  yaz(16, 434, 18, false, kGri, s);
  std::snprintf(s, sizeof s, "%d kazazede", n);
  yaz(16, 462, 18, false, kGri, s);

  yuvarlakKutu(8, kAltDugmeUst, kSolEn - 16, kAltDugmeBoy, kKoyu);
  yaz(kSolEn / 2, kAltDugmeUst + 12, 24, true, kBeyaz, "Olay özeti", 1);
  yaz(kSolEn / 2, kAltDugmeUst + 46, 18, false, kBeyaz, "ATT için QR", 1);
}

void tabloCiz(const Canta& canta, uint32_t simdiMs) {
  char s[96];
  int liste[kKitBoyu];
  const int n = kullanilanlar(canta, simdiMs, liste);

  kutu(0, 0, kEn, kBaslikBoy, kKoyu);
  std::snprintf(s, sizeof s, "TRİYAJ-360  ·  Kit %03d", canta.kitNo());
  yaz(16, 15, 28, true, kBeyaz, s);
  yuvarlakKutu(kYeniOlayX, 8, kEn - kYeniOlayX - 8, 48, kZemin);
  yaz((kYeniOlayX + kEn - 8) / 2, 20, 20, true, kBeyaz, "Yeni olay", 1);

  solTarafCiz(canta, liste, n, simdiMs);

  // Tablonun başlıkları; sütunların sol kenarı.
  const int sutun[5] = {kSolEn + 8, 480, 552, 636, 706};
  yaz(sutun[0], 70, 18, false, kGri, "Bileklik");
  yaz(sutun[1], 70, 18, false, kGri, "Nabız");
  yaz(sutun[2], 70, 18, false, kGri, "Oksijen");
  yaz(sutun[3], 70, 18, false, kGri, "Nefes");
  yaz(sutun[4], 70, 18, false, kGri, "Göz");
  yaz(kEn - 16, 70, 18, false, kGri, "Sonraki kontrol", 2);

  if (n == 0) {
    yaz((kSolEn + kEn) / 2, 270, 28, false, kGri, "Henüz kazazede yok", 1);
    yaz((kSolEn + kEn) / 2, 314, 24, false, kGri, "Boş bilekliği tak, düğmesine bas", 1);
  }
  const EkranBilgisi e = canta.ekranBilgisi(simdiMs);
  for (int i = 0; i < n; ++i) {
    const int k = liste[i];
    const int y = kSatirUst + i * kSatirBoy;
    const Kazazede& h = canta.kit()[k];
    const Degerler d = canta.degerler(k, simdiMs);

    if (e.siraVar && e.siraKazazede == k) {  // sıradaki kazazedenin satırı belli olsun
      kutu(kSolEn, y, kEn - kSolEn, kSatirBoy - 1, kKoyu);
      yuvarlakKutu(sutun[0] - 3, y, 182, 49, kBeyaz);
    }
    yuvarlakKutu(sutun[0], y + 3, 176, 43, renkRengi(d.renk));
    std::snprintf(s, sizeof s, "H%02d", k + 1);
    yaz(sutun[0] + 8, y + 8, 28, true, yaziRengi(d.renk), s);
    yaz(sutun[0] + 170, y + 14, 18, false, yaziRengi(d.renk), renkAdi(d.renk), 2);

    // Sensör sorunu varsa değerlerin altında yazar; değerler biraz yukarı kayar.
    if (sorunVar(d.bileklik) && d.bileklik == d.solunum) {
      std::snprintf(s, sizeof s, "Bileklik ve kanül %s", sensorAdi(d.bileklik));
    } else if (sorunVar(d.bileklik) && sorunVar(d.solunum)) {
      std::snprintf(s, sizeof s, "Bileklik %s, kanül %s", sensorAdi(d.bileklik), sensorAdi(d.solunum));
    } else if (sorunVar(d.bileklik)) {
      std::snprintf(s, sizeof s, "Bileklik %s", sensorAdi(d.bileklik));
    } else if (sorunVar(d.solunum)) {
      std::snprintf(s, sizeof s, "Kanül %s", sensorAdi(d.solunum));
    } else {
      s[0] = '\0';
    }
    const int yDeger = s[0] == '\0' ? y + 11 : y;
    const int sorunEn = yaz(sutun[1], y + 26, 18, false, kTuruncu, s);

    nabizYazisi(canta, k, simdiMs, s, sizeof s);
    yaz(sutun[1], yDeger, 24, true, kBeyaz, s);
    oksijenYazisi(d, s, sizeof s);
    yaz(sutun[2], yDeger, 24, true, kBeyaz, s);
    nefesYazisi(d, s, sizeof s);
    yaz(sutun[3], yDeger, 24, true, kBeyaz, s);
    yaz(sutun[4], yDeger + 2, 20, false, kBeyaz, gozAdi(h.bulgular.gozTepkisi));
    // Üstte neye ne zaman bakılacağı, altta son bakış.
    const bool simdiBak = kontrolYazisi(canta, e, k, simdiMs, s, sizeof s);
    yaz(kEn - 16, y + 2, 20, simdiBak, simdiBak ? kTuruncu : kBeyaz, s, 2);
    const int dk = sonBakisDk(h, simdiMs);
    if (dk < 0) std::snprintf(s, sizeof s, "hiç bakılmadı");
    else std::snprintf(s, sizeof s, "son bakış %d dk", dk);
    // İki sensörün sorunu farklıysa yazısı uzundur: son bakış yazılmaz, üst üste binmesin.
    if (sorunEn < 340) yaz(kEn - 16, y + 26, 18, false, kGri, s, 2);
    kutu(kSolEn, y + kSatirBoy - 1, kEn - kSolEn, 1, kKoyu);
  }
}

// --- Kazazede ---

// Kayıttaki bir dakikanın grafikte gösterilen değeri: 0 nabız, 1 nefes, 2 oksijen.
int grafikDegeri(const DakikaKaydi& d, int hangisi) {
  if (hangisi == 0) return d.nabizYok ? 0 : d.nabiz;
  if (hangisi == 1) return d.nefesYok ? 0 : d.nefes;
  return d.spo2;
}

// Değerin yanındaki etiket: renkli zeminde kısa yazı. x, y: sağ üst köşesi.
void etiket(int x, int y, Renk k, const char* s) {
  yuvarlakKutu(x - 116, y, 116, 32, renkRengi(k));
  yaz(x - 58, y + 5, 18, true, yaziRengi(k), s, 1);
}

// Değerin durumu: yeşil NORMAL, sarı YÜKSEK ya da DÜŞÜK, kırmızı KRİTİK.
void durumEtiketi(int x, int y, Durum durum, int deger, const Aralik& a) {
  if (durum == Durum::Normal) etiket(x, y, Renk::Yesil, "NORMAL");
  if (durum == Durum::Kritik) etiket(x, y, Renk::Kirmizi, "KRİTİK");
  if (durum == Durum::Anormal) etiket(x, y, Renk::Sari, deger > a.normalUst ? "YÜKSEK" : "DÜŞÜK");
}

// Bir grafiğin ayarları.
struct Grafik {
  int hangisi;  // grafikDegeri'ndeki sıra
  int alt;      // ölçeğin altı ve üstü; sınırlar ve değerler dışarı taşarsa adım adım genişler
  int ust;
  int adim;
  bool sinirVar;  // normal bant ve kritik sınırlar gösterilsin mi
  Aralik sinir;
  int sure = kGrafikDakika;  // grafikte kaç dakika var
};

// Değerin grafikteki yeri.
int grafikY(int v, int alt, int ust, int y0, int y1) {
  return y1 - 8 - (v - alt) * (y1 - y0 - 16) / (ust - alt);
}

// simdiMs'den önceki g.sure dakikanın grafiği, y0 ile y1 arasında. Gölgeli bant normal aralık, kesik kırmızı
// çizgiler kritik sınırlar, büyük nokta son değerdir.
void grafikCiz(const Kazazede& h, uint32_t simdiMs, int y0, int y1, const Grafik& g) {
  char s[16];
  const int x0 = kGrafikX0;
  const int x1 = kGrafikX1;
  const int sag = x1 - 10;  // "şimdi"nin yeri; son nokta kenara taşmasın

  // Ölçek sınırları ve bütün değerleri içine alır.
  int alt = g.alt;
  int ust = g.ust;
  while (g.sinirVar && g.sinir.kritikAlt < alt) alt -= g.adim;
  while (g.sinirVar && g.sinir.kritikUst > ust) ust += g.adim;
  for (int i = 0; i < h.gecmis.adet(); ++i) {
    const DakikaKaydi& d = h.gecmis.kayit(i);
    const int v = grafikDegeri(d, g.hangisi);
    if (farkMs(simdiMs, d.bitisMs) / 60000 > g.sure || v < 0) continue;
    while (v < alt) alt -= g.adim;
    while (v > ust) ust += g.adim;
  }

  kutu(x0, y0, x1 - x0, y1 - y0, kZemin);
  // Soldaki iki sayı: normal aralığın sınırları; sınır yoksa ölçeğin uçları.
  int altSayi = alt;
  int ustSayi = ust;
  if (g.sinirVar) {
    altSayi = g.sinir.normalAlt;
    ustSayi = g.sinir.normalUst;
    const int bantUst = grafikY(ustSayi, alt, ust, y0, y1);
    kutu(x0, bantUst, x1 - x0, grafikY(altSayi, alt, ust, y0, y1) - bantUst, kNormalBant);
    for (int x = x0; x + 8 <= x1; x += 14) {
      kutu(x, grafikY(g.sinir.kritikAlt, alt, ust, y0, y1), 8, 2, kKritikCizgi);
      kutu(x, grafikY(g.sinir.kritikUst, alt, ust, y0, y1), 8, 2, kKritikCizgi);
    }
  }
  int ustY = grafikY(ustSayi, alt, ust, y0, y1) - 11;
  int altY = grafikY(altSayi, alt, ust, y0, y1) - 11;
  if (altY - ustY < 20) {  // iki sayı üst üste binmesin
    const int orta = (altY + ustY) / 2;
    ustY = orta - 10;
    altY = orta + 10;
  }
  std::snprintf(s, sizeof s, "%d", ustSayi);
  yaz(x0 - 10, ustY, 18, false, kGri, s, 2);
  std::snprintf(s, sizeof s, "%d", altSayi);
  yaz(x0 - 10, altY, 18, false, kGri, s, 2);
  for (int i = 1; i < 3; ++i) kutu(sag - i * (sag - x0) / 3, y0, 1, y1 - y0, kIzgara);

  bool oncekiVar = false;  // bir önceki dakikanın değeri var
  bool degerVar = false;   // en az bir değer çizildi
  int ox = 0;
  int oy = 0;
  for (int i = 0; i < h.gecmis.adet(); ++i) {
    const DakikaKaydi& d = h.gecmis.kayit(i);
    const int dk = farkMs(simdiMs, d.bitisMs) / 60000;
    const int v = grafikDegeri(d, g.hangisi);
    if (dk < 0 || dk > g.sure || v < 0) {  // grafiğin dışında ya da değer yok: çizgi kopar
      oncekiVar = false;
      continue;
    }
    const int x = sag - dk * (sag - x0) / g.sure;
    const int y = grafikY(v, alt, ust, y0, y1);
    if (oncekiVar) cizgi(ox, oy, x, y, kMavi);
    else kutu(x - 1, y - 1, 3, 3, kMavi);  // tek başına kalan değer de görünsün
    oncekiVar = true;
    degerVar = true;
    ox = x;
    oy = y;
  }
  if (degerVar) {
    daire(ox, oy, 8, kZemin);
    daire(ox, oy, 5, kBeyaz);
  } else {
    yaz((x0 + x1) / 2, (y0 + y1) / 2 - 11, 18, false, kGri, "Değer yok", 1);
  }
}

// Bir değerin satırı: solda adı, kendisi ve durumu, sağda grafiği.
constexpr int kDegerBoy = 114;
void degerSatiri(const Kazazede& h, uint32_t simdiMs, int y, const char* ad, const char* deger,
                 const char* birim, const char* altYazi, const Grafik& g) {
  yuvarlakKutu(8, y, kEn - 16, kDegerBoy, kGrafikZemini);
  yaz(24, y + 8, 20, true, kGri, ad);
  const int en = yaz(24, y + 31, 44, true, kBeyaz, deger);
  if (deger[0] >= '0' && deger[0] <= '9') yaz(24 + en + 8, y + 56, 18, false, kGri, birim);
  yaz(24, y + 85, 18, false, kGri, altYazi);
  grafikCiz(h, simdiMs, y + 10, y + kDegerBoy - 10, g);
}

// Alttaki küçük bilgi: üstte adı, altında değeri. Döner: değerin eni.
int bilgi(int x, const char* ad, const char* s) {
  yaz(x, kAltDugmeUst + 10, 18, false, kGri, ad);
  return yaz(x, kAltDugmeUst + 36, 28, true, kBeyaz, s);
}

// Grafiklerin altı: solda işaretlerin anlamı, sağda zaman. son: en sağdaki anın adı.
void grafikAltiCiz(int y, int sure, const char* son) {
  char s[32];
  kutu(24, y + 5, 16, 12, kNormalBant);
  yaz(46, y, 18, false, kGri, "normal");
  kutu(130, y + 10, 8, 2, kKritikCizgi);
  kutu(142, y + 10, 8, 2, kKritikCizgi);
  yaz(158, y, 18, false, kGri, "kritik sınır");
  const int sag = kGrafikX1 - 10;
  std::snprintf(s, sizeof s, "%d dk önce", sure);
  yaz(kGrafikX0, y, 18, false, kGri, s);
  std::snprintf(s, sizeof s, "%d", sure * 2 / 3);
  yaz(sag - 2 * (sag - kGrafikX0) / 3, y, 18, false, kGri, s, 1);
  std::snprintf(s, sizeof s, "%d", sure / 3);
  yaz(sag - (sag - kGrafikX0) / 3, y, 18, false, kGri, s, 1);
  yaz(kGrafikX1, y, 18, false, kGri, son, 2);
}

// Alttaki göz tepkisi ve durumunun rengi.
void gozBilgisi(const Kazazede& h, Durum durum) {
  const int x = 24 + bilgi(24, "Göz tepkisi", gozAdi(h.bulgular.gozTepkisi)) + 22;
  if (durum == Durum::Normal) daire(x, kAltDugmeUst + 54, 9, renkRengi(Renk::Yesil));
  if (durum == Durum::Anormal) daire(x, kAltDugmeUst + 54, 9, renkRengi(Renk::Sari));
  if (durum == Durum::Kritik) daire(x, kAltDugmeUst + 54, 9, renkRengi(Renk::Kirmizi));
}

void kazazedeCiz(const Canta& canta, int k, uint32_t simdiMs) {
  char s[160];
  char altYazi[32];
  char kod[16];
  const Kazazede& h = canta.kit()[k];
  const Degerler d = canta.degerler(k, simdiMs);
  const Karar karar = kazazedeKarari(h, simdiMs);
  const Bulgular b = anlikBulgular(h, simdiMs);
  const DegerDurumlari durum = degerDurumlari(b);

  kutu(0, 0, kEn, kBaslikBoy, renkRengi(d.renk));
  geriDugmesi(yaziRengi(d.renk));
  kazazedeKodu(canta.kitNo(), k, kod, sizeof kod);
  yaz(kEn / 2, 11, 36, true, yaziRengi(d.renk), kod, 1);
  yaz(kEn - 20, 15, 28, true, yaziRengi(d.renk), renkAdi(d.renk), 2);

  // Rengin sebebi.
  switch (d.renk) {
    case Renk::Kirmizi:
      if (d.nefesAliyor == Cevap::Hayir) std::snprintf(s, sizeof s, "Nefes yok");
      else std::snprintf(s, sizeof s, "Kritik: %s", adimAdi(karar.adim));
      break;
    case Renk::Sari: std::snprintf(s, sizeof s, "Normal değil: %s", adimAdi(karar.adim)); break;
    case Renk::Yesil: std::snprintf(s, sizeof s, "Üç değer normal"); break;
    case Renk::Mor: std::snprintf(s, sizeof s, "Yaşam belirtisi yok"); break;
    default: std::snprintf(s, sizeof s, "Eksik: %s", adimAdi(karar.adim)); break;
  }
  yaz(20, 70, 24, true, kBeyaz, s);
  std::snprintf(s, sizeof s, "Bileklik %s · kanül %s", sensorAdi(d.bileklik), sensorAdi(d.solunum));
  yaz(kEn - 20, 74, 18, false, (sorunVar(d.bileklik) || sorunVar(d.solunum)) ? kTuruncu : kGri, s, 2);

  const char* oykuler[kOykuSayisi] = {"düşme", "kafa çarpması", "bayılma", "enkaz altında kalma",
                                      "yanık"};
  int yer = std::snprintf(s, sizeof s, "Öykü:");
  bool oykuVarMi = false;
  for (int i = 0; i < kOykuSayisi; ++i) {
    if (!oykuVar(h, static_cast<Oyku>(i))) continue;
    yer += std::snprintf(s + yer, sizeof s - yer, "%s %s", oykuVarMi ? "," : "", oykuler[i]);
    oykuVarMi = true;
  }
  if (!oykuVarMi) std::snprintf(s + yer, sizeof s - yer, " yok");
  yaz(20, 101, 18, false, kGri, s);

  // Üç değer. Sınırlar ve etiketler renk kuralınınkiler (lib/triyaj); yaş seçilmediyse
  // sınırlar gösterilmez.
  const Esikler e;
  const Aralik& nabizSiniri = nabizAraligi(b.yas, e);
  const Aralik& nefesSiniri = solunumAraligi(b.yas, e);
  const int etiketX = 312;

  const int y1 = 128;
  nabizYazisi(canta, k, simdiMs, s, sizeof s);
  std::snprintf(altYazi, sizeof altYazi, "normal %d-%d", nabizSiniri.normalAlt, nabizSiniri.normalUst);
  if (!h.turSecildi) std::snprintf(altYazi, sizeof altYazi, "yaş grubu seçilmedi");
  degerSatiri(h, simdiMs, y1, "Nabız", s, "/dk", altYazi,
              {0, 40, 140, 10, h.turSecildi, nabizSiniri});
  if (s[0] != '-' && (h.turSecildi || s[0] == 'y')) {
    durumEtiketi(etiketX, y1 + 40, durum.nabiz, d.nabiz, nabizSiniri);
  }

  const int y2 = y1 + kDegerBoy + 6;
  nefesYazisi(d, s, sizeof s);
  std::snprintf(altYazi, sizeof altYazi, "normal %d-%d", nefesSiniri.normalAlt, nefesSiniri.normalUst);
  if (!h.turSecildi) std::snprintf(altYazi, sizeof altYazi, "yaş grubu seçilmedi");
  // Sayısı normal olsa da kritik sayılan iki hâl.
  if (b.nefesDuzensiz && b.yas != Yas::Yetiskin) std::snprintf(altYazi, sizeof altYazi, "nefes düzensiz");
  if (b.nefesDurdu && s[0] != 'y') std::snprintf(altYazi, sizeof altYazi, "nefes bir kez durdu");
  degerSatiri(h, simdiMs, y2, "Nefes", s, "/dk", altYazi,
              {1, 5, 35, 5, h.turSecildi, nefesSiniri});
  if (s[0] != '-' && (h.turSecildi || s[0] == 'y')) {
    durumEtiketi(etiketX, y2 + 40, durum.solunum, d.nefesHizi, nefesSiniri);
  }

  const int y3 = y2 + kDegerBoy + 6;
  oksijenYazisi(d, s, sizeof s);
  degerSatiri(h, simdiMs, y3, "Oksijen", s, "", "rengi etkilemez", {2, 80, 100, 10, false, {}});

  grafikAltiCiz(y3 + kDegerBoy + 1, kGrafikDakika, "şimdi");

  // En alt: göz tepkisi, yaş, son bakış ve QR düğmesi.
  yuvarlakKutu(8, kAltDugmeUst, kQrDugmeX - 16, kAltDugmeBoy, kGrafikZemini);
  gozBilgisi(h, durum.goz);
  bilgi(300, "Yaş grubu", h.turSecildi ? yasAdi(h.bulgular.yas) : "-");
  const int dk = sonBakisDk(h, simdiMs);
  if (dk < 0) std::snprintf(s, sizeof s, "yok");
  else std::snprintf(s, sizeof s, "%d dk önce", dk);
  bilgi(500, "Son bakış", s);
  yuvarlakKutu(kQrDugmeX, kAltDugmeUst, kEn - 8 - kQrDugmeX, kAltDugmeBoy, kKoyu);
  yaz((kQrDugmeX + kEn - 8) / 2, kAltDugmeUst + 24, 28, true, kBeyaz, "ATT için QR", 1);
}

// --- QR ---

// QR sağda, ekranın bütün yüksekliğinde: ne kadar büyükse telefon o kadar kolay okur.
// Solda geri düğmesi ve açıklama.
void qrCiz(const Canta& canta, int k, uint32_t simdiMs) {
  char kod[16];
  const int sol = kEn - kBoy;  // sol tarafın eni
  kutu(0, 0, sol, kBaslikBoy, kKoyu);
  geriDugmesi(kBeyaz);
  if (k >= 0) kazazedeKodu(canta.kitNo(), k, kod, sizeof kod);
  yaz(sol / 2, 180, 36, true, kBeyaz, k >= 0 ? kod : "Olay özeti", 1);

  // Metin dakikada bir ya da sayfa yeni açılınca hazırlanır; arada QR değişmez, telefon
  // okurken kareler oynamaz.
  if (qrKazazede != k || farkMs(simdiMs, qrMs) >= kQrYenilemeMs) {
    int bas = 0;
    if (ornekVeri) bas = std::snprintf(qrYazi, sizeof qrYazi, "DENEME · ÖRNEK VERİ\n\n");
    char* metin = qrYazi + bas;
    const int yer = static_cast<int>(sizeof qrYazi) - bas;
    int n = 0;
    if (k < 0) n = olayOzeti(canta.kit(), kKitBoyu, canta.kitNo(), simdiMs, metin, yer);
    else n = kazazedeMetni(canta.kit()[k], canta.kitNo(), k, simdiMs, metin, yer);
    qrVar = n > 0 && qrResmiYap(qrYazi, qrResim);
    qrKazazede = k;
    qrMs = simdiMs;
  }
  if (!qrVar) {
    yaz(sol / 2, 260, 24, false, kBeyaz, "QR hazırlanamadı", 1);
    return;
  }

  // Beyaz zemin, çevresinde 4 kare boşluk (QR standardı), siyah kareler.
  const int kenar = qrcodegen_getSize(qrResim);
  const int kare = kBoy / (kenar + 8);
  const int boy = kare * (kenar + 8);
  const int x0 = sol + (kBoy - boy) / 2;
  const int y0 = (kBoy - boy) / 2;
  kutu(x0, y0, boy, boy, kBeyaz);
  for (int j = 0; j < kenar; ++j) {
    for (int i = 0; i < kenar; ++i) {
      if (qrcodegen_getModule(qrResim, i, j)) {
        kutu(x0 + (4 + i) * kare, y0 + (4 + j) * kare, kare, kare, kSiyah);
      }
    }
  }
  yaz(sol / 2, 260, 24, true, kBeyaz, "Telefon kamerasıyla", 1);
  yaz(sol / 2, 292, 24, true, kBeyaz, "okutun", 1);
  yaz(sol / 2, 360, 18, false, kGri, "Dakikada bir yenilenir", 1);
  yaz(sol / 2, 388, 18, false, kGri, "5 dakika dokunulmazsa kapanır", 1);
}

// Alt banttaki iki düğme; boş yazılan çizilmez.
void ikiDugme(const char* sol, const char* sag) {
  const char* yazilar[2] = {sol, sag};
  for (int i = 0; i < 2; ++i) {
    if (yazilar[i][0] == '\0') continue;
    const int x = i == 0 ? 8 : kEn / 2 + 8;
    yuvarlakKutu(x, kAltDugmeUst, kEn / 2 - 16, kAltDugmeBoy, kKoyu);
    yaz(x + kEn / 4 - 8, kAltDugmeUst + 24, 28, true, kBeyaz, yazilar[i], 1);
  }
}

// --- Yeni olay ---

void yeniOlayCiz(const Canta& canta, const EkranSecimi& secim, uint32_t simdiMs) {
  char s[96];
  int liste[kKitBoyu];
  const int n = kullanilanlar(canta, simdiMs, liste);
  kutu(0, 0, kEn, kBaslikBoy, kKoyu);
  geriDugmesi(kBeyaz);
  yaz(kEn / 2, 11, 36, true, kBeyaz, "Yeni olay", 1);

  yaz(kEn / 2, 92, 36, true, kBeyaz, "Emin misiniz?", 1);
  std::snprintf(s, sizeof s, "Bu olayda %d kazazede var.", n);
  yaz(kEn / 2, 152, 28, false, kBeyaz, s, 1);
  yaz(kEn / 2, 206, 24, false, kGri, "Kayıtları silinmez, merkezde arşive yazılır.", 1);
  yaz(kEn / 2, 240, 24, false, kGri, "Tablo boşalır, yeni olaya baştan başlanır.", 1);
  yaz(kEn / 2, 288, 24, false, kTuruncu, "Bileklikler kazazedelerden çıkarılmış olmalı.", 1);

  yuvarlakKutu(kEvetX, kEvetUst, kEn - 2 * kEvetX, kEvetBoy, renkRengi(Renk::Kirmizi));
  yaz(kEn / 2, kEvetUst + 23, 28, true, kBeyaz, "Evet, yeni olay başlat", 1);
  if (secim.arsivHatasi) {
    yaz(kEn / 2, kEvetUst + kEvetBoy + 24, 24, true, kTuruncu,
        "Arşiv yazılamadı: yeni olay başlamadı.", 1);
  }

  ikiDugme("Vazgeç", "Eski olaylar");
}

// --- Eski olaylar ---

// Okunan eski olayın (eskiKit) kazazedelerini sayar, bilinen son dakikasını bulur.
EskiOlay eskiOlayOzetle(int no) {
  EskiOlay o;
  o.no = no;
  o.okundu = true;
  bool var = false;
  uint32_t bas = 0;
  eskiSonMs = 0;
  for (const Kazazede& h : eskiKit) {
    if (!h.olculdu && h.gecmis.adet() == 0) continue;  // bu bileklik kullanılmadı
    ++o.kazazede;
    for (int j = 0; j < 5; ++j) {
      if (sonRenk(h) == kRenkler[j]) ++o.renkler[j];
    }
    const int son = sonDakika(h);
    if (son < 0) continue;
    const uint32_t ilkMs = h.gecmis.kayit(0).bitisMs - 60000;
    const uint32_t sonMs = h.gecmis.kayit(son).bitisMs;
    if (!var || farkMs(ilkMs, bas) < 0) bas = ilkMs;
    if (!var || farkMs(sonMs, eskiSonMs) > 0) eskiSonMs = sonMs;
    var = true;
  }
  if (var) o.dakika = (farkMs(eskiSonMs, bas) + 30000) / 60000;
  return o;
}

bool eskiOlayAc(const Canta& canta, int no, uint32_t simdiMs) {
  return arsivOku(no, eskiKit, kKitBoyu, canta.kitNo(), simdiMs);
}

// Listenin bir yaprağını okur.
void eskiYaprakAc(const Canta& canta, int yaprak, uint32_t simdiMs) {
  eskiSatirAdet = 0;
  for (int i = yaprak * kEskiSatir; i < eskiAdet && eskiSatirAdet < kEskiSatir; ++i) {
    EskiOlay o;
    o.no = eskiNolar[i];
    if (eskiOlayAc(canta, o.no, simdiMs)) o = eskiOlayOzetle(o.no);
    eskiOlaylar[eskiSatirAdet] = o;
    ++eskiSatirAdet;
  }
}

void eskiOlaylarCiz(const EkranSecimi& secim) {
  char s[64];
  kutu(0, 0, kEn, kBaslikBoy, kKoyu);
  geriDugmesi(kBeyaz);
  yaz(kEn - 20, 15, 28, true, kBeyaz, "Eski olaylar", 2);
  if (eskiAdet == 0) {
    yaz(kEn / 2, 250, 28, true, kBeyaz, "Eski olay yok", 1);
    yaz(kEn / 2, 294, 24, false, kGri, "Yeni olay başlatılınca biten olay buraya gelir.", 1);
  }
  for (int i = 0; i < eskiSatirAdet; ++i) {
    const EskiOlay& o = eskiOlaylar[i];
    const int y = kEskiUst + i * kEskiBoy;
    yuvarlakKutu(8, y, kEn - 16, kEskiBoy - 8, kGrafikZemini);
    std::snprintf(s, sizeof s, "Olay %d", o.no);
    yaz(28, y + 14, 28, true, kBeyaz, s);
    if (!o.okundu) {
      yaz(220, y + 18, 24, false, kTuruncu, "Dosyası okunamadı");
      continue;
    }
    std::snprintf(s, sizeof s, "%d kazazede", o.kazazede);
    yaz(220, y + 18, 24, false, kBeyaz, s);
    std::snprintf(s, sizeof s, "%d dk kayıt", o.dakika);
    yaz(420, y + 18, 24, false, kGri, s);
    int x = 620;  // her renkten kaç kazazede var; olmayan renk yazılmaz
    for (int j = 0; j < 5; ++j) {
      if (o.renkler[j] == 0) continue;
      yuvarlakKutu(x, y + 12, 56, 38, renkRengi(kRenkler[j]));
      std::snprintf(s, sizeof s, "%d", o.renkler[j]);
      yaz(x + 28, y + 15, 24, true, yaziRengi(kRenkler[j]), s, 1);
      x += 64;
    }
    yaz(kEn - 28, y + 10, 36, true, kGri, "›", 2);
  }
  if (eskiAdet > kEskiSatir) {
    const bool yeniVar = secim.eskiYaprak > 0;
    const bool eskiVar = (secim.eskiYaprak + 1) * kEskiSatir < eskiAdet;
    ikiDugme(yeniVar ? "‹ Daha yeni" : "", eskiVar ? "Daha eski ›" : "");
  }
}

// Bir dakikanın değeri (grafikDegeri) yazı olarak: "88", "yok" ya da "-".
void dakikaYazisi(const Kazazede& h, int hangisi, char* s, int boyut) {
  const int son = sonDakika(h);
  const int v = son >= 0 ? grafikDegeri(h.gecmis.kayit(son), hangisi) : -1;
  if (v < 0) std::snprintf(s, boyut, "-");
  else if (v == 0) std::snprintf(s, boyut, "yok");
  else std::snprintf(s, boyut, hangisi == 2 ? "%%%d" : "%d", v);
}

void eskiBaslikCiz(int no, SDL_Color zemin, SDL_Color yazi) {
  char s[32];
  kutu(0, 0, kEn, kBaslikBoy, zemin);
  geriDugmesi(yazi);
  std::snprintf(s, sizeof s, "ESKİ OLAY %d", no);
  yaz(kEn - 20, 15, 28, true, yazi, s, 2);
}

// Eski olayın kazazedeleri, bileklik sırasıyla. Döner: adet.
int eskiListe(int liste[kKitBoyu]) {
  int n = 0;
  for (int i = 0; i < kKitBoyu; ++i) {
    if (!eskiKit[i].olculdu && eskiKit[i].gecmis.adet() == 0) continue;
    liste[n] = i;
    ++n;
  }
  return n;
}

void eskiTabloCiz(int no) {
  char s[32];
  const EskiOlay o = eskiOlayOzetle(no);
  eskiBaslikCiz(no, kKoyu, kBeyaz);
  renkSayilariCiz(o.renkler);
  yuvarlakKutu(8, 290, kSolEn - 16, 130, kGrafikZemini);
  yaz(kSolEn / 2, 304, 24, true, kBeyaz, "Yalnız bakılır", 1);
  yaz(kSolEn / 2, 342, 18, false, kGri, "Olaydaki son değerler", 1);
  std::snprintf(s, sizeof s, "%d kazazede · %d dk kayıt", o.kazazede, o.dakika);
  yaz(kSolEn / 2, 376, 18, false, kGri, s, 1);
  yaz(kSolEn / 2, 440, 18, false, kGri, "Grafik için satıra dokun", 1);

  const int sutun[6] = {kSolEn + 8, 490, 590, 700, 800, kEn - 16};
  const char* adlar[6] = {"Bileklik", "Nabız", "Oksijen", "Nefes", "Göz", "Yaş"};
  for (int i = 0; i < 6; ++i) yaz(sutun[i], 70, 18, false, kGri, adlar[i], i == 5 ? 2 : 0);
  int liste[kKitBoyu];
  const int n = eskiListe(liste);
  for (int i = 0; i < n; ++i) {
    const Kazazede& h = eskiKit[liste[i]];
    const Renk renk = sonRenk(h);
    const int y = kSatirUst + i * kSatirBoy;
    yuvarlakKutu(sutun[0], y + 3, 176, 43, renkRengi(renk));
    std::snprintf(s, sizeof s, "H%02d", liste[i] + 1);
    yaz(sutun[0] + 8, y + 8, 28, true, yaziRengi(renk), s);
    yaz(sutun[0] + 170, y + 14, 18, false, yaziRengi(renk), renkAdi(renk), 2);
    const int hangisi[3] = {0, 2, 1};  // sütun sırası: nabız, oksijen, nefes
    for (int j = 0; j < 3; ++j) {
      dakikaYazisi(h, hangisi[j], s, sizeof s);
      yaz(sutun[j + 1], y + 11, 24, true, kBeyaz, s);
    }
    yaz(sutun[4], y + 13, 20, false, kBeyaz, gozAdi(h.bulgular.gozTepkisi));
    yaz(sutun[5], y + 13, 20, false, kGri, h.turSecildi ? yasAdi(h.bulgular.yas) : "-", 2);
    kutu(kSolEn, y + kSatirBoy - 1, kEn - kSolEn, 1, kKoyu);
  }
}

void eskiKazazedeCiz(int no, int k) {
  char s[32];
  char altYazi[32];
  const Kazazede& h = eskiKit[k];
  const Renk renk = sonRenk(h);
  eskiBaslikCiz(no, renkRengi(renk), yaziRengi(renk));
  std::snprintf(s, sizeof s, "H%02d · %s", k + 1, renkAdi(renk));
  yaz(kEn / 2 + 80, 11, 36, true, yaziRengi(renk), s, 1);
  yaz(20, 76, 24, true, kBeyaz, "Olaydaki son değerler");

  // Grafikte olayın bütün kaydı görünsün: 30, 60, 90 ya da 120 dakika.
  const int gecen = h.gecmis.adet() > 0 ? farkMs(eskiSonMs, h.gecmis.kayit(0).bitisMs) / 60000 : 0;
  int sure = kGrafikDakika;
  while (sure < gecen && sure < Gecmis::kKapasite) sure += kGrafikDakika;

  const Esikler e;
  const Aralik sinirlar[3] = {nabizAraligi(h.bulgular.yas, e), solunumAraligi(h.bulgular.yas, e), {}};
  const char* adlar[3] = {"Nabız", "Nefes", "Oksijen"};
  const Grafik grafikler[3] = {{0, 40, 140, 10, h.turSecildi, sinirlar[0], sure},
                               {1, 5, 35, 5, h.turSecildi, sinirlar[1], sure},
                               {2, 80, 100, 10, false, {}, sure}};
  for (int j = 0; j < 3; ++j) {
    dakikaYazisi(h, j, s, sizeof s);
    if (j == 2) std::snprintf(altYazi, sizeof altYazi, "rengi etkilemez");
    else if (!h.turSecildi) std::snprintf(altYazi, sizeof altYazi, "yaş grubu seçilmedi");
    else std::snprintf(altYazi, sizeof altYazi, "normal %d-%d", sinirlar[j].normalAlt, sinirlar[j].normalUst);
    degerSatiri(h, eskiSonMs, 128 + j * (kDegerBoy + 6), adlar[j], s, j == 2 ? "" : "/dk", altYazi,
                grafikler[j]);
  }
  grafikAltiCiz(128 + 3 * (kDegerBoy + 6) - 5, sure, "olayın sonu");

  yuvarlakKutu(8, kAltDugmeUst, kEn - 16, kAltDugmeBoy, kGrafikZemini);
  gozBilgisi(h, degerDurumlari(h.bulgular).goz);
  bilgi(300, "Yaş grubu", h.turSecildi ? yasAdi(h.bulgular.yas) : "-");
  bool durdu = h.bulgular.nefesDurdu;  // kazazedenin nefesi olayda hiç durdu mu
  for (int i = 0; i < h.gecmis.adet(); ++i) durdu = durdu || h.gecmis.kayit(i).nefesYok;
  bilgi(500, "Nefesi durdu mu", durdu ? "evet" : "hayır");
}

}  // namespace

bool yaziTipleriniAc(const char* normal, const char* kalin) {
  for (int i = 0; i < kBoySayisi; ++i) {
    yaziTipi[0][i] = TTF_OpenFont(normal, kBoylar[i]);
    yaziTipi[1][i] = TTF_OpenFont(kalin, kBoylar[i]);
    if (yaziTipi[0][i] == nullptr || yaziTipi[1][i] == nullptr) return false;
  }
  return true;
}

void ekraniCiz(SDL_Renderer* cizici, const Canta& canta, EkranSecimi& secim, uint32_t simdiMs) {
  r = cizici;
  ornekVeri = secim.deneme;
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);  // yarı saydam kenar pikselleri için
  if (secim.sayfa != MerkezSayfasi::Tablo && farkMs(simdiMs, secim.dokunmaMs) > kQrKapanmaMs) {
    secim.sayfa = MerkezSayfasi::Tablo;  // gizlilik: uzun süre dokunulmadı
  }
  kutu(0, 0, kEn, kBoy, kZemin);
  if (secim.sayfa == MerkezSayfasi::Kazazede) kazazedeCiz(canta, secim.kazazede, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::Qr) qrCiz(canta, secim.kazazede, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::YeniOlay) yeniOlayCiz(canta, secim, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::EskiOlaylar) eskiOlaylarCiz(secim);
  else if (secim.sayfa == MerkezSayfasi::EskiTablo) eskiTabloCiz(secim.eskiNo);
  else if (secim.sayfa == MerkezSayfasi::EskiKazazede) eskiKazazedeCiz(secim.eskiNo, secim.kazazede);
  else tabloCiz(canta, simdiMs);
  // Deneme modu her sayfada belli olsun: örnek değerler gerçek ölçüm sanılmasın.
  if (secim.deneme && secim.sayfa == MerkezSayfasi::Tablo) {
    yuvarlakKutu(kDenemeX, 8, kDenemeEn, 48, kTuruncu);
    yaz(kDenemeX + kDenemeEn / 2, 9, 20, true, kSiyah, "DENEME · ÖRNEK VERİ", 1);
    // Örnek olay başlayalı ne kadar oldu. Günün saati sanılmasın diye sözle yazılır.
    char s[64];
    std::snprintf(s, sizeof s, "Olay başlayalı %u dk %u sn oldu",
                  static_cast<unsigned>(simdiMs / 60000), static_cast<unsigned>(simdiMs / 1000 % 60));
    yaz(kDenemeX + kDenemeEn / 2, 32, 18, false, kSiyah, s, 1);
  } else if (secim.deneme) {
    yuvarlakKutu(140, 12, 270, 40, kTuruncu);
    yaz(275, 20, 20, true, kSiyah, "DENEME · ÖRNEK VERİ", 1);
  }
}

void dokunuldu(EkranSecimi& secim, const Canta& canta, int x, int y, uint32_t simdiMs) {
  secim.dokunmaMs = simdiMs;
  const bool geri = y < kBaslikBoy && x < 200;
  const bool altta = y >= kAltDugmeUst;
  if (secim.sayfa == MerkezSayfasi::Tablo) {
    if (y < kBaslikBoy && x >= kYeniOlayX) {
      secim.sayfa = MerkezSayfasi::YeniOlay;
      secim.arsivHatasi = false;
      return;
    }
    if (altta && x < kSolEn) {
      secim.sayfa = MerkezSayfasi::Qr;
      secim.kazazede = -1;
      qrKazazede = -2;
      return;
    }
    int liste[kKitBoyu];
    const int n = kullanilanlar(canta, simdiMs, liste);
    const int satir = (y - kSatirUst) / kSatirBoy;
    if (x >= kSolEn && y >= kSatirUst && satir < n) {
      secim.sayfa = MerkezSayfasi::Kazazede;
      secim.kazazede = liste[satir];
    }
  } else if (secim.sayfa == MerkezSayfasi::Kazazede) {
    if (geri) {
      secim.sayfa = MerkezSayfasi::Tablo;
    } else if (altta && x >= kQrDugmeX) {
      secim.sayfa = MerkezSayfasi::Qr;
      qrKazazede = -2;
    }
  } else if (secim.sayfa == MerkezSayfasi::YeniOlay) {
    if (altta && x >= kEn / 2) {
      eskiAdet = arsivListele(eskiNolar);
      secim.eskiYaprak = 0;
      eskiYaprakAc(canta, 0, simdiMs);
      secim.sayfa = MerkezSayfasi::EskiOlaylar;
    } else if (geri || altta) {
      secim.sayfa = MerkezSayfasi::Tablo;  // vazgeçildi
    } else if (y >= kEvetUst && y < kEvetUst + kEvetBoy && x >= kEvetX &&
               x < kEn - kEvetX) {
      secim.yeniOlay = true;
    }
  } else if (secim.sayfa == MerkezSayfasi::EskiOlaylar) {
    const int satir = (y - kEskiUst) / kEskiBoy;
    if (geri) {
      secim.sayfa = MerkezSayfasi::YeniOlay;
    } else if (altta) {
      int yaprak = secim.eskiYaprak + (x < kEn / 2 ? -1 : 1);
      if (yaprak < 0 || yaprak * kEskiSatir >= eskiAdet) return;
      secim.eskiYaprak = yaprak;
      eskiYaprakAc(canta, yaprak, simdiMs);
    } else if (y >= kEskiUst && satir < eskiSatirAdet && eskiOlaylar[satir].okundu &&
               eskiOlayAc(canta, eskiOlaylar[satir].no, simdiMs)) {
      secim.eskiNo = eskiOlaylar[satir].no;
      secim.sayfa = MerkezSayfasi::EskiTablo;
    }
  } else if (secim.sayfa == MerkezSayfasi::EskiTablo) {
    int liste[kKitBoyu];
    const int n = eskiListe(liste);
    const int satir = (y - kSatirUst) / kSatirBoy;
    if (geri) {
      secim.sayfa = MerkezSayfasi::EskiOlaylar;
    } else if (x >= kSolEn && y >= kSatirUst && satir < n) {
      secim.kazazede = liste[satir];
      secim.sayfa = MerkezSayfasi::EskiKazazede;
    }
  } else if (secim.sayfa == MerkezSayfasi::EskiKazazede) {
    if (geri) secim.sayfa = MerkezSayfasi::EskiTablo;
  } else if (geri) {
    secim.sayfa = secim.kazazede >= 0 ? MerkezSayfasi::Kazazede : MerkezSayfasi::Tablo;
  }
}
