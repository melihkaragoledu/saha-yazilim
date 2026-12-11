#include "ekran.h"

#include <SDL_ttf.h>

#include <cstdio>

#include "kayit.h"
#include "kol.h"  // qrResmiYap, kQrYenilemeMs, kQrKapanmaMs: personel bilekliğindeki QR ile aynı
#include "qrcodegen.h"
#include "sira.h"  // kullanimda

namespace {

constexpr int kEn = 720;
constexpr int kBoy = 1280;
constexpr int kBaslikBoy = 110;    // kazazede ve QR sayfasının üst bandı
constexpr int kSatirUst = 340;     // tablonun ilk satırı
constexpr int kSatirBoy = 80;
constexpr int kAltDugmeUst = 1170;  // alttaki düğme
constexpr int kYeniOlayX = 530;     // tablonun sağ üstündeki "Yeni olay" düğmesi
constexpr int kEvetUst = 700;       // "Emin misiniz?" sayfasının "Evet" düğmesi
constexpr int kEvetBoy = 120;

// Yazı boyları (piksel) ve her boyun normal ve kalın yazı tipi.
constexpr int kBoySayisi = 6;
const int kBoylar[kBoySayisi] = {22, 26, 30, 36, 40, 44};
TTF_Font* yaziTipi[2][kBoySayisi] = {};  // [0 normal, 1 kalın][boy]

SDL_Renderer* r = nullptr;  // ekraniCiz verir

const SDL_Color kZemin = {18, 18, 22, 255};
const SDL_Color kKoyu = {48, 48, 56, 255};
const SDL_Color kGrafikZemini = {32, 32, 38, 255};
const SDL_Color kBeyaz = {255, 255, 255, 255};
const SDL_Color kSiyah = {0, 0, 0, 255};
const SDL_Color kGri = {150, 150, 160, 255};
const SDL_Color kTuruncu = {255, 160, 40, 255};
const SDL_Color kMavi = {110, 180, 255, 255};

// QR sayfasının metni ve resmi; dakikada bir yeniden hazırlanır.
char qrYazi[kQrEnFazlaBayt + 1];
uint8_t qrResim[kQrResimBayt];
bool qrVar = false;
int qrKazazede = -2;  // resmin kimin için hazırlandığı; -2 = yeniden hazırlanmalı
uint32_t qrMs = 0;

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

const char* sebepAdi(Sebep s) {
  switch (s) {
    case Sebep::Kotulesti: return "rengi değişti";
    case Sebep::NefesDondu: return "nefesi geri geldi";
    case Sebep::IlkBakis: return "ilk bakış yapılmadı";
    case Sebep::YeniKazazede: return "yeni kazazede";
    case Sebep::Sensor: return "sensörü yerine tak";
    default: return "göz tepkisini yeniden ölç";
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

void cizgi(int x1, int y1, int x2, int y2, SDL_Color c) {
  SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
  for (int k = -1; k <= 1; ++k) SDL_RenderDrawLine(r, x1, y1 + k, x2, y2 + k);  // 3 piksel kalın
}

// Yazı. y: yazının üstü. hiza: 0 x'ten başlar, 1 x ortasında, 2 x'te biter.
void yaz(int x, int y, int boy, bool kalin, SDL_Color c, const char* s, int hiza = 0) {
  if (s[0] == '\0') return;
  int sec = 0;  // boy listede yoksa ondan küçük en büyük boy
  for (int i = 0; i < kBoySayisi; ++i) {
    if (kBoylar[i] <= boy) sec = i;
  }
  SDL_Surface* yuzey = TTF_RenderUTF8_Blended(yaziTipi[kalin ? 1 : 0][sec], s, c);
  if (yuzey == nullptr) return;
  SDL_Texture* doku = SDL_CreateTextureFromSurface(r, yuzey);
  SDL_Rect yer = {x, y, yuzey->w, yuzey->h};
  if (hiza == 1) yer.x = x - yuzey->w / 2;
  if (hiza == 2) yer.x = x - yuzey->w;
  SDL_RenderCopy(r, doku, nullptr, &yer);
  SDL_DestroyTexture(doku);
  SDL_FreeSurface(yuzey);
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

void geriDugmesi(SDL_Color yazi) { yaz(24, 34, 36, true, yazi, "‹ Geri"); }

// --- Tablo ---

void tabloCiz(const Canta& canta, uint32_t simdiMs) {
  char s[96];
  int liste[kKitBoyu];
  const int n = kullanilanlar(canta, simdiMs, liste);

  kutu(0, 0, kEn, 90, kKoyu);
  std::snprintf(s, sizeof s, "TRİYAJ-360  ·  Kit %03d", canta.kitNo());
  yaz(24, 22, 36, true, kBeyaz, s);
  kutu(kYeniOlayX, 14, kEn - kYeniOlayX - 12, 62, kZemin);
  yaz((kYeniOlayX + kEn - 12) / 2, 28, 26, true, kBeyaz, "Yeni olay", 1);

  // Renklere göre kazazede sayısı.
  const Renk renkler[5] = {Renk::Kirmizi, Renk::Sari, Renk::Yesil, Renk::Mor, Renk::Belirsiz};
  int sayi[5] = {};
  for (int i = 0; i < n; ++i) {
    const Renk k = canta.degerler(liste[i], simdiMs).renk;
    for (int j = 0; j < 5; ++j) {
      if (renkler[j] == k) ++sayi[j];
    }
  }
  for (int j = 0; j < 5; ++j) {
    const int x = 8 + j * 142;
    kutu(x, 100, 134, 92, renkRengi(renkler[j]));
    yaz(x + 67, 106, 22, false, yaziRengi(renkler[j]), renkAdi(renkler[j]), 1);
    std::snprintf(s, sizeof s, "%d", sayi[j]);
    yaz(x + 67, 134, 44, true, yaziRengi(renkler[j]), s, 1);
  }

  // Sıradaki kazazede ve sürmekte olan ziyaret.
  const EkranBilgisi e = canta.ekranBilgisi(simdiMs);
  if (!e.siraVar) std::snprintf(s, sizeof s, "Gidilecek kazazede yok");
  else if (e.siraKazazede < 0) std::snprintf(s, sizeof s, "Sıradaki: yeni kazazede");
  else std::snprintf(s, sizeof s, "Sıradaki: H%02d · %s", e.siraKazazede + 1, sebepAdi(e.sebep));
  yaz(24, 206, 30, true, kBeyaz, s);
  if (e.ziyaretKazazede >= 0 && e.ekran != Ekran::Bitti) {
    std::snprintf(s, sizeof s, "Ziyarette: H%02d", e.ziyaretKazazede + 1);
  } else {
    std::snprintf(s, sizeof s, "Ziyaret yok");
  }
  yaz(24, 250, 26, false, kGri, s);
  std::snprintf(s, sizeof s, "%d kazazede", n);
  yaz(kEn - 24, 250, 26, false, kGri, s, 2);

  // Tablonun başlıkları; sütunların sol kenarı.
  const int sutun[5] = {8, 168, 270, 380, 470};
  yaz(sutun[0], 302, 22, false, kGri, "Bileklik");
  yaz(sutun[1], 302, 22, false, kGri, "Nabız");
  yaz(sutun[2], 302, 22, false, kGri, "Oksijen");
  yaz(sutun[3], 302, 22, false, kGri, "Nefes");
  yaz(sutun[4], 302, 22, false, kGri, "Göz");
  yaz(kEn - 8, 302, 22, false, kGri, "Son bakış", 2);

  if (n == 0) {
    yaz(kEn / 2, 520, 30, false, kGri, "Henüz kazazede yok", 1);
    yaz(kEn / 2, 566, 26, false, kGri, "Boş bilekliği tak, düğmesine bas", 1);
  }
  for (int i = 0; i < n; ++i) {
    const int k = liste[i];
    const int y = kSatirUst + i * kSatirBoy;
    const Kazazede& h = canta.kit()[k];
    const Degerler d = canta.degerler(k, simdiMs);

    kutu(8, y + 4, 150, 72, renkRengi(d.renk));
    std::snprintf(s, sizeof s, "H%02d", k + 1);
    yaz(83, y + 6, 36, true, yaziRengi(d.renk), s, 1);
    yaz(83, y + 48, 22, false, yaziRengi(d.renk), renkAdi(d.renk), 1);

    nabizYazisi(canta, k, simdiMs, s, sizeof s);
    yaz(sutun[1], y + 8, 36, true, kBeyaz, s);
    oksijenYazisi(d, s, sizeof s);
    yaz(sutun[2], y + 8, 36, true, kBeyaz, s);
    nefesYazisi(d, s, sizeof s);
    yaz(sutun[3], y + 8, 36, true, kBeyaz, s);
    yaz(sutun[4], y + 14, 26, false, kBeyaz, gozAdi(h.bulgular.gozTepkisi));
    const int dk = sonBakisDk(h, simdiMs);
    if (dk < 0) std::snprintf(s, sizeof s, "yok");
    else std::snprintf(s, sizeof s, "%d dk", dk);
    yaz(kEn - 8, y + 12, 30, false, kBeyaz, s, 2);

    // Sensör sorunu varsa satırın altında.
    if (sorunVar(d.bileklik) && sorunVar(d.solunum)) {
      std::snprintf(s, sizeof s, "Bileklik %s, kanül %s", sensorAdi(d.bileklik), sensorAdi(d.solunum));
    } else if (sorunVar(d.bileklik)) {
      std::snprintf(s, sizeof s, "Bileklik %s", sensorAdi(d.bileklik));
    } else if (sorunVar(d.solunum)) {
      std::snprintf(s, sizeof s, "Kanül %s", sensorAdi(d.solunum));
    } else {
      s[0] = '\0';
    }
    yaz(sutun[1], y + 50, 22, false, kTuruncu, s);
    kutu(0, y + kSatirBoy - 1, kEn, 1, kKoyu);
  }

  kutu(8, kAltDugmeUst, kEn - 16, 100, kKoyu);
  yaz(kEn / 2, kAltDugmeUst + 28, 36, true, kBeyaz, "Olay özeti · ATT için QR", 1);
}

// --- Kazazede ---

// Kayıttaki bir dakikanın grafikte gösterilen değeri: 0 nabız, 1 nefes, 2 oksijen.
int grafikDegeri(const DakikaKaydi& d, int hangisi) {
  if (hangisi == 0) return d.nabizYok ? 0 : d.nabiz;
  if (hangisi == 1) return d.nefesYok ? 0 : d.nefes;
  return d.spo2;
}

// Son 30 dakikanın grafiği; y: grafiğin üstü, 200 piksel yüksek.
void grafikCiz(const Kazazede& h, uint32_t simdiMs, int y, const char* ad, int hangisi, int alt,
               int ust) {
  char s[16];
  const int x0 = 100;
  const int x1 = kEn - 20;
  const int y0 = y + 34;
  const int y1 = y + 190;
  yaz(24, y, 26, true, kBeyaz, ad);
  kutu(x0, y0, x1 - x0, y1 - y0, kGrafikZemini);
  std::snprintf(s, sizeof s, "%d", ust);
  yaz(x0 - 10, y0, 22, false, kGri, s, 2);
  std::snprintf(s, sizeof s, "%d", alt);
  yaz(x0 - 10, y1 - 26, 22, false, kGri, s, 2);

  bool oncekiVar = false;
  int ox = 0;
  int oy = 0;
  for (int i = 0; i < h.gecmis.adet(); ++i) {
    const DakikaKaydi& d = h.gecmis.kayit(i);
    const int dk = farkMs(simdiMs, d.bitisMs) / 60000;
    const int v = grafikDegeri(d, hangisi);
    if (dk > kGrafikDakika || v < 0) {  // grafiğin dışında ya da değer yok: çizgi kopar
      oncekiVar = false;
      continue;
    }
    const int x = x1 - dk * (x1 - x0) / kGrafikDakika;
    int sinirli = v;
    if (sinirli < alt) sinirli = alt;
    if (sinirli > ust) sinirli = ust;
    const int py = y1 - (sinirli - alt) * (y1 - y0) / (ust - alt);
    if (oncekiVar) cizgi(ox, oy, x, py, kMavi);
    kutu(x - 4, py - 4, 9, 9, kMavi);
    oncekiVar = true;
    ox = x;
    oy = py;
  }
}

// Değer kutusu: üstte küçük gri ad, altında büyük değer.
void deger(int x, int y, const char* ad, const char* s) {
  yaz(x, y, 22, false, kGri, ad);
  yaz(x, y + 28, 40, true, kBeyaz, s);
}

void kazazedeCiz(const Canta& canta, int k, uint32_t simdiMs) {
  char s[160];
  char kod[16];
  const Kazazede& h = canta.kit()[k];
  const Degerler d = canta.degerler(k, simdiMs);
  const Karar karar = kazazedeKarari(h, simdiMs);

  kutu(0, 0, kEn, kBaslikBoy, renkRengi(d.renk));
  geriDugmesi(yaziRengi(d.renk));
  kazazedeKodu(canta.kitNo(), k, kod, sizeof kod);
  yaz(kEn / 2, 28, 44, true, yaziRengi(d.renk), kod, 1);
  yaz(kEn - 24, 38, 30, true, yaziRengi(d.renk), renkAdi(d.renk), 2);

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
  yaz(24, 126, 30, true, kBeyaz, s);

  nabizYazisi(canta, k, simdiMs, s, sizeof s);
  deger(24, 180, "Nabız (dakikada)", s);
  oksijenYazisi(d, s, sizeof s);
  deger(256, 180, "Oksijen", s);
  nefesYazisi(d, s, sizeof s);
  deger(488, 180, "Nefes (dakikada)", s);
  deger(24, 290, "Göz tepkisi", gozAdi(h.bulgular.gozTepkisi));
  deger(256, 290, "Yaş grubu", h.turSecildi ? yasAdi(h.bulgular.yas) : "-");
  const int dk = sonBakisDk(h, simdiMs);
  if (dk < 0) std::snprintf(s, sizeof s, "yok");
  else std::snprintf(s, sizeof s, "%d dk", dk);
  deger(488, 290, "Son bakış (önce)", s);

  // Öykü ve sensörler.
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
  yaz(24, 400, 26, false, kBeyaz, s);
  std::snprintf(s, sizeof s, "Bileklik %s · kanül %s", sensorAdi(d.bileklik), sensorAdi(d.solunum));
  yaz(24, 438, 26, false, (sorunVar(d.bileklik) || sorunVar(d.solunum)) ? kTuruncu : kGri, s);

  grafikCiz(h, simdiMs, 490, "Nabız", 0, 0, 200);
  grafikCiz(h, simdiMs, 700, "Nefes", 1, 0, 60);
  grafikCiz(h, simdiMs, 910, "Oksijen", 2, 70, 100);
  yaz(100, 1104, 22, false, kGri, "30 dk önce");
  yaz(kEn - 20, 1104, 22, false, kGri, "şimdi", 2);

  kutu(8, kAltDugmeUst, kEn - 16, 100, kKoyu);
  yaz(kEn / 2, kAltDugmeUst + 28, 36, true, kBeyaz, "ATT için QR", 1);
}

// --- QR ---

void qrCiz(const Canta& canta, int k, uint32_t simdiMs) {
  char kod[16];
  kutu(0, 0, kEn, kBaslikBoy, kKoyu);
  geriDugmesi(kBeyaz);
  if (k >= 0) kazazedeKodu(canta.kitNo(), k, kod, sizeof kod);
  yaz(kEn / 2, 28, 44, true, kBeyaz, k >= 0 ? kod : "Olay özeti", 1);

  // Metin dakikada bir ya da sayfa yeni açılınca hazırlanır; arada QR değişmez, telefon
  // okurken kareler oynamaz.
  if (qrKazazede != k || farkMs(simdiMs, qrMs) >= kQrYenilemeMs) {
    int n = 0;
    if (k < 0) n = olayOzeti(canta.kit(), kKitBoyu, canta.kitNo(), simdiMs, qrYazi, sizeof qrYazi);
    else n = kazazedeMetni(canta.kit()[k], canta.kitNo(), k, simdiMs, qrYazi, sizeof qrYazi);
    qrVar = n > 0 && qrResmiYap(qrYazi, qrResim);
    qrKazazede = k;
    qrMs = simdiMs;
  }
  if (!qrVar) {
    yaz(kEn / 2, 500, 30, false, kBeyaz, "QR hazırlanamadı", 1);
    return;
  }

  // Beyaz zemin, çevresinde 4 kare boşluk (QR standardı), siyah kareler.
  const int kenar = qrcodegen_getSize(qrResim);
  const int kare = (kEn - 40) / (kenar + 8);
  const int boy = kare * (kenar + 8);
  const int x0 = (kEn - boy) / 2;
  const int y0 = 140;
  kutu(x0, y0, boy, boy, kBeyaz);
  for (int j = 0; j < kenar; ++j) {
    for (int i = 0; i < kenar; ++i) {
      if (qrcodegen_getModule(qrResim, i, j)) {
        kutu(x0 + (4 + i) * kare, y0 + (4 + j) * kare, kare, kare, kSiyah);
      }
    }
  }
  yaz(kEn / 2, y0 + boy + 30, 30, true, kBeyaz, "Telefon kamerasıyla okutun", 1);
  yaz(kEn / 2, y0 + boy + 76, 22, false, kGri, "Dakikada bir yenilenir", 1);
  yaz(kEn / 2, y0 + boy + 106, 22, false, kGri, "5 dakika dokunulmazsa kapanır", 1);
}

// --- Yeni olay ---

void yeniOlayCiz(const Canta& canta, const EkranSecimi& secim, uint32_t simdiMs) {
  char s[96];
  int liste[kKitBoyu];
  const int n = kullanilanlar(canta, simdiMs, liste);
  kutu(0, 0, kEn, kBaslikBoy, kKoyu);
  geriDugmesi(kBeyaz);
  yaz(kEn / 2, 28, 44, true, kBeyaz, "Yeni olay", 1);

  yaz(kEn / 2, 260, 44, true, kBeyaz, "Emin misiniz?", 1);
  std::snprintf(s, sizeof s, "Bu olayda %d kazazede var.", n);
  yaz(kEn / 2, 350, 30, false, kBeyaz, s, 1);
  yaz(kEn / 2, 420, 26, false, kGri, "Kayıtları silinmez, merkezde arşive yazılır.", 1);
  yaz(kEn / 2, 460, 26, false, kGri, "Tablo boşalır, yeni olaya baştan başlanır.", 1);
  yaz(kEn / 2, 530, 26, false, kTuruncu, "Bileklikler kazazedelerden çıkarılmış olmalı.", 1);

  kutu(60, kEvetUst, kEn - 120, kEvetBoy, renkRengi(Renk::Kirmizi));
  yaz(kEn / 2, kEvetUst + 38, 36, true, kBeyaz, "Evet, yeni olay başlat", 1);
  if (secim.arsivHatasi) {
    yaz(kEn / 2, kEvetUst + kEvetBoy + 40, 26, true, kTuruncu,
        "Arşiv yazılamadı: yeni olay başlamadı.", 1);
  }

  kutu(8, kAltDugmeUst, kEn - 16, 100, kKoyu);
  yaz(kEn / 2, kAltDugmeUst + 28, 36, true, kBeyaz, "Vazgeç", 1);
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
  if (secim.sayfa != MerkezSayfasi::Tablo && farkMs(simdiMs, secim.dokunmaMs) > kQrKapanmaMs) {
    secim.sayfa = MerkezSayfasi::Tablo;  // gizlilik: uzun süre dokunulmadı
  }
  kutu(0, 0, kEn, kBoy, kZemin);
  if (secim.sayfa == MerkezSayfasi::Kazazede) kazazedeCiz(canta, secim.kazazede, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::Qr) qrCiz(canta, secim.kazazede, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::YeniOlay) yeniOlayCiz(canta, secim, simdiMs);
  else tabloCiz(canta, simdiMs);
}

void dokunuldu(EkranSecimi& secim, const Canta& canta, int x, int y, uint32_t simdiMs) {
  secim.dokunmaMs = simdiMs;
  const bool geri = y < kBaslikBoy && x < 240;
  const bool altDugme = y >= kAltDugmeUst;
  if (secim.sayfa == MerkezSayfasi::Tablo) {
    if (y < 90 && x >= kYeniOlayX) {
      secim.sayfa = MerkezSayfasi::YeniOlay;
      secim.arsivHatasi = false;
      return;
    }
    if (altDugme) {
      secim.sayfa = MerkezSayfasi::Qr;
      secim.kazazede = -1;
      qrKazazede = -2;
      return;
    }
    int liste[kKitBoyu];
    const int n = kullanilanlar(canta, simdiMs, liste);
    const int satir = (y - kSatirUst) / kSatirBoy;
    if (y >= kSatirUst && satir < n) {
      secim.sayfa = MerkezSayfasi::Kazazede;
      secim.kazazede = liste[satir];
    }
  } else if (secim.sayfa == MerkezSayfasi::Kazazede) {
    if (geri) {
      secim.sayfa = MerkezSayfasi::Tablo;
    } else if (altDugme) {
      secim.sayfa = MerkezSayfasi::Qr;
      qrKazazede = -2;
    }
  } else if (secim.sayfa == MerkezSayfasi::YeniOlay) {
    if (geri || altDugme) {
      secim.sayfa = MerkezSayfasi::Tablo;  // vazgeçildi
    } else if (y >= kEvetUst && y < kEvetUst + kEvetBoy && x >= 60 && x < kEn - 60) {
      secim.yeniOlay = true;
    }
  } else if (geri) {
    secim.sayfa = secim.kazazede >= 0 ? MerkezSayfasi::Kazazede : MerkezSayfasi::Tablo;
  }
}
