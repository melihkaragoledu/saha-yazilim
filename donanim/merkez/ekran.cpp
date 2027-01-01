#include "ekran.h"

#include <SDL_ttf.h>

#include <cmath>
#include <cstdio>
#include <cstring>

#include "fis.h"
#include "kayit.h"
#include "qr.h"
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
constexpr int kYasUst = 196;        // Bakış sayfası: yaş grubu düğmeleri
constexpr int kOlayUst = 318;       // Bakış sayfası: olay düğmelerinin ilk satırı
constexpr int kBakisBoy = 76;       // ikisinin de boyu
constexpr int kOlayAra = 86;
constexpr int kBaktimX = 352;       // "Baktım" düğmesinin sol kenarı; solunda "Grafikler"
constexpr int kBakisDugmeEn = 462;  // kazazede sayfasının sol altındaki "Bakış" düğmesi
constexpr int kBulX = 622;          // Bakış ve Kazazede sayfasının üstündeki "Bul" düğmesi
constexpr int kBulEn = 200;
constexpr int kBilgiDugmeX = 486;   // kazazede sayfasının altındaki "Bilgiler" düğmesi
constexpr int kBilgiDugmeEn = 262;
constexpr int kSecenekUst = 154;    // soru sayfasında seçeneklerin ilk satırı; satırda 3 düğme
constexpr int kSecenekEn = 322;
constexpr int kSecenekBoy = 82;
constexpr int kSecenekAraX = 335;   // iki düğmenin sol kenarları (üst kenarları) arası
constexpr int kSecenekAraY = 92;
constexpr int kYokUst = 436;        // "Yok" ve "Bilmiyor" düğmeleri
constexpr int kYokBoy = 62;
constexpr int kEvetHayirUst = 180;  // "Konuşabiliyor mu?" sayfasının düğmeleri
constexpr int kEvetHayirBoy = 220;
constexpr int kOzetUst = 116;       // bilgi özetinin ilk satırı
constexpr int kOzetBoy = 64;
constexpr int kDuzeltX = 856;       // özette satırın "Düzelt" düğmesi
constexpr int kSilEn = 330;         // özette "Hepsini sil" düğmesi
constexpr int kQrDugmeX = 756;      // kazazede sayfasının sağ altındaki "QR" düğmesi
constexpr int kYazdirX = 890;       // QR düğmesinin sağındaki "Yazdır" düğmesi
constexpr int kAltKucukEn = 126;    // QR ve Yazdır düğmelerinin eni
constexpr int kFisX = 242;          // Fiş sayfasında önizlemenin sol kenarı
constexpr int kEvetX = 212;         // "Evet" düğmesinin sol kenarı; düğme ortada
constexpr int kEvetUst = 350;       // "Emin misiniz?" sayfasının "Evet" düğmesi
constexpr int kEvetBoy = 80;
constexpr int kCikisX = 660;        // "Yeni olay" sayfasının üstündeki "Çıkış" düğmesi
constexpr int kCikisEn = 160;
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
// Bilgi düğmeleri mavi: kırmızı, sarı, yeşil ve mor triyaj rengidir, karışmasın.
const SDL_Color kMavi = {35, 105, 215, 255};
const SDL_Color kAcikKoyu = {70, 70, 82, 255};
const SDL_Color kYesilYazi = {70, 205, 105, 255};
// Grafiğin zemini: değer normal, normal değil, kritik.
const SDL_Color kNormalBolge = {28, 74, 50, 255};
const SDL_Color kAraBolge = {88, 76, 26, 255};
const SDL_Color kKritikBolge = {96, 36, 40, 255};
const SDL_Color kCizgi = {225, 238, 255, 255};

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

const char* kOlculemedi = "ölçülemedi";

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

const char* yasAdi(Yas y) {
  switch (y) {
    case Yas::Cocuk: return "Çocuk";
    case Yas::Bebek: return "Bebek";
    default: return "Yetişkin";
  }
}

const Yas kYaslar[3] = {Yas::Yetiskin, Yas::Cocuk, Yas::Bebek};
const char* kOlayAdlari[kOykuSayisi] = {"Düşme", "Kafa çarpması", "Bayılma", "Enkaz altı", "Yanık"};

const char* adimAdi(Adim a) {
  switch (a) {
    case Adim::Dolasim: return "nabız";
    case Adim::Oksijen: return "oksijen";
    default: return "-";
  }
}

// Cihaz kontrolü siradakiKutusu'nda yazılır.
const char* sebepAdi(Sebep s) {
  switch (s) {
    case Sebep::NabizDurdu: return "nabzı durdu";
    case Sebep::Kotulesti: return "rengi değişti";
    case Sebep::NabizDondu: return "nabzı geri geldi";
    default: return "ilk bakış yapılmadı";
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

// Cihaz takılıydı, çıktı ya da sustu.
bool cikti(SensorDurumu d) { return d == SensorDurumu::TemasYok || d == SensorDurumu::Kayip; }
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

// Tablodaki bir değer: kritikse kırmızı, normal dışıysa sarı kutuda; değilse düz beyaz yazı.
void tabloDegeri(int x, int y, const char* s, Durum durum) {
  SDL_Color yazi = kBeyaz;
  if (durum == Durum::Kritik || durum == Durum::Anormal) {
    const Renk k = durum == Durum::Kritik ? Renk::Kirmizi : Renk::Sari;
    yuvarlakKutu(x - 8, y, 84, 29, renkRengi(k));
    yazi = yaziRengi(k);
  }
  if (std::strcmp(s, kOlculemedi) == 0) yaz(x, y + 4, 18, true, kTuruncu, s);
  else yaz(x, y, 24, true, yazi, s);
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

// Gelmeyen değer: ilk bakış bitene kadar "-" (ölçülüyor), sonra "ölçülemedi".
void nabizYazisi(const Kazazede& h, const Degerler& d, char* s, int boyut) {
  if (d.nabizVar == Cevap::Hayir) std::snprintf(s, boyut, "yok");
  else if (d.nabiz > 0) std::snprintf(s, boyut, "%d", d.nabiz);
  else std::snprintf(s, boyut, "%s", h.olculdu || (cikti(d.bileklik) && d.parmak != SensorDurumu::Okuyor) ? kOlculemedi : "-");
}

void oksijenYazisi(const Kazazede& h, const Degerler& d, char* s, int boyut) {
  if (d.spo2 > 0) std::snprintf(s, boyut, "%%%d", d.spo2);
  else std::snprintf(s, boyut, "%s", h.olculdu || cikti(d.parmak) ? kOlculemedi : "-");
}

// Değerlerin altındaki uyarı: hangi cihaz kontrol edilmeli, nabız durduysa son değeri. Yoksa boş.
// Döner: uyarı yalnız parmak cihazı için mi (oksijenin altına yazılır, ötekiler nabzın altına).
bool uyariYazisi(const Kazazede& h, const Degerler& d, char* s, int boyut) {
  const bool bilek = sorunVar(d.bileklik);
  const bool parmak = sorunVar(d.parmak);
  const char* ad = "";
  bool yalnizParmak = false;
  if (d.nabizVar == Cevap::Hayir) {
    if (h.sonNabiz > 0) {
      std::snprintf(s, boyut, "Nabız durdu · son ölçülen %d", h.sonNabiz);
      return false;
    }
  } else if (d.bileklik == SensorDurumu::Kararsiz || d.parmak == SensorDurumu::Kararsiz) {
    ad = "Kazazede kıpırdıyor";
  } else if (bilek && parmak) {
    ad = "Cihazları kontrol et";
  } else if (bilek) {
    ad = "Bilek cihazını kontrol et";
  } else if (parmak) {
    yalnizParmak = true;
    ad = "Parmak cihazını kontrol et";
    if (h.olculdu && h.parmakSorunuGoruldu) ad = "Parmak cihazı takılamadı";  // personel gördü
  }
  std::snprintf(s, boyut, "%s", ad);
  return yalnizParmak;
}

// Personelin gitmesi gereken bu kazazede mi? Yalnız bu kazazede sorulur; sira: sebebi.
bool gidilmeli(const Kazazede& h, uint32_t simdiMs, SiraOgesi& sira) {
  return siraHazirla(&h, 1, simdiMs, &sira) > 0;
}

// Son bakıştan beri geçen dakika; hiç bakılmadıysa -1.
int sonBakisDk(const Kazazede& h, uint32_t simdiMs) {
  if (!h.olculdu) return -1;
  return farkMs(simdiMs, h.sonBakisMs) / 60000;
}

// Tablonun son sütunu: personel bu kazazedeye neden gitmeli (ör. "Nabzı durdu"). Sebep yoksa
// "Cihazlar izliyor": iki değer sürekli ölçülür, gitmeye gerek yok.
// Döner: şimdi bakılmalı mı.
bool kontrolYazisi(const Canta& canta, const EkranBilgisi& e, int k, uint32_t simdiMs, char* s,
                   int boyut) {
  SiraOgesi sira;
  if (gidilmeli(canta.kit()[k], simdiMs, sira) && e.siraVar) {
    switch (sira.sebep) {
      case Sebep::NabizDurdu: std::snprintf(s, boyut, "Nabzı durdu"); break;
      case Sebep::Kotulesti: std::snprintf(s, boyut, "Rengi değişti"); break;
      case Sebep::NabizDondu: std::snprintf(s, boyut, "Nabzı geri geldi"); break;
      case Sebep::IlkBakis: std::snprintf(s, boyut, "İlk bakış · şimdi"); break;
      default: std::snprintf(s, boyut, "Cihaza bak"); break;
    }
    return true;
  }
  std::snprintf(s, boyut, "Cihazlar izliyor");
  return false;
}

void geriDugmesi(SDL_Color yazi) { yaz(20, 15, 28, true, yazi, "‹ Geri"); }

// Bilekliğin ışığını yanıp söndüren düğme. Aranırken beyaz; bileklikten haber gelmiyorsa basılmaz.
void bulDugmesi(const Canta& canta, int k, uint32_t simdiMs) {
  const bool araniyor = canta.aranan(simdiMs) == k;
  const int orta = kBulX + kBulEn / 2;
  yuvarlakKutu(kBulX, 8, kBulEn, 48, araniyor ? kBeyaz : kZemin);
  if (!canta.ulasilir(k, simdiMs)) yaz(orta, 21, 18, false, kGri, "Bul: bağlantı yok", 1);
  else if (araniyor) yaz(orta, 20, 20, true, kSiyah, "Işığı durdur", 1);
  else yaz(orta, 17, 24, true, kBeyaz, "Bul", 1);
}

// "Bul" düğmesine dokunuldu mu? Dokunulduysa aramayı başlatır ya da bitirir.
bool bulDokunuldu(const EkranSecimi& secim, Canta& canta, int x, int y, uint32_t simdiMs) {
  if (y >= kBaslikBoy || x < kBulX || x >= kBulX + kBulEn) return false;
  const int k = secim.kazazede;
  if (canta.ulasilir(k, simdiMs) || canta.aranan(simdiMs) == k) canta.bulDokun(k, simdiMs);
  return true;
}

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

// Sol taraftaki kutu: personel şimdi kime gitmeli? Dokununca o işin sayfası açılır. Halleri:
//   - Biri kötüleşti ya da ona hiç bakılmadı: "ÖNCELİKLİ KAZAZEDE", kazazedenin renginde büyük kutu.
//   - Yalnız cihaz kontrolü gerekiyor: "SIRADAKİ KONTROL", koyu kutu. Yeşil biri
//     kırmızılardan önce gidilecek sanılmasın diye kırmızılara bakıldığı da yazar.
//   - Gidilecek kimse yok: önce "Başka kazazede var mı?" (yoksa dokunulur), sonra
//     "SIRADA: BİLGİ AL". O da bittiyse kaç kazazedeye bakıldığı, cihazların izlediği.
void siradakiKutusu(const Canta& canta, const EkranBilgisi& e, const int liste[], int n,
                    uint32_t simdiMs) {
  char s[48];
  const int orta = kSolEn / 2;
  Renk k = Renk::Belirsiz;
  if (e.siraVar) k = canta.degerler(e.siraKazazede, simdiMs).renk;

  if (e.baskaSor) {
    yuvarlakKutu(8, 290, kSolEn - 16, 130, kBeyaz);
    yuvarlakKutu(12, 294, kSolEn - 24, 122, kGrafikZemini);
    yaz(orta, 300, 18, true, kBeyaz, "Başka kazazede var mı?", 1);
    yaz(orta, 330, 18, false, kBeyaz, "Varsa: yeni bileklik tak", 1);
    yuvarlakKutu(28, 362, kSolEn - 56, 46, kMavi);
    yaz(orta, 374, 18, true, kBeyaz, "Yok, herkese bakıldı", 1);
    return;
  }

  if (e.bilgiKazazede >= 0) {  // dokununca soruları açılır
    yuvarlakKutu(8, 290, kSolEn - 16, 130, kBeyaz);
    yuvarlakKutu(12, 294, kSolEn - 24, 122, kMavi);
    yaz(orta, 302, 18, true, kBeyaz, "SIRADA: BİLGİ AL", 1);
    std::snprintf(s, sizeof s, "H%02d", e.bilgiKazazede + 1);
    yaz(orta, 324, 44, true, kBeyaz, s, 1);
    yaz(orta, 384, 18, false, kBeyaz, "soruları açmak için dokun", 1);
    return;
  }

  if (!e.siraVar) {
    yuvarlakKutu(8, 290, kSolEn - 16, 130, kGrafikZemini);
    yaz(orta, 298, 18, true, kGri, "BEKLEYEN KAZAZEDE YOK", 1);
    if (hepsineBakildi(canta, liste, n, simdiMs, false)) {
      std::snprintf(s, sizeof s, "✓ %d kazazedeye bakıldı", n);
      yaz(orta, 324, 18, true, kYesilYazi, s, 1);
    }
    if (n > 0) {
      yaz(orta, 358, 18, false, kBeyaz, "Cihazlar izliyor, biri", 1);
      yaz(orta, 384, 18, false, kBeyaz, "kötüleşirse burada yazar", 1);
    }
    return;
  }

  if (e.sebep == Sebep::Sensor) {
    yuvarlakKutu(8, 290, kSolEn - 16, 130, kGri);
    yuvarlakKutu(10, 292, kSolEn - 20, 126, kGrafikZemini);
    yaz(orta, 298, 18, true, kBeyaz, "SIRADAKİ KONTROL", 1);
    yuvarlakKutu(orta - 50, 323, 100, 38, renkRengi(k));
    std::snprintf(s, sizeof s, "H%02d", e.siraKazazede + 1);
    yaz(orta, 325, 28, true, yaziRengi(k), s, 1);
    yaz(orta, 366, 18, false, kBeyaz, "cihazlarını kontrol et", 1);
    if (k != Renk::Kirmizi && hepsineBakildi(canta, liste, n, simdiMs, true)) {
      yaz(orta, 391, 18, true, kYesilYazi, "✓ Kırmızılara bakıldı", 1);
    }
    return;
  }

  yuvarlakKutu(8, 290, kSolEn - 16, 130, kBeyaz);
  yuvarlakKutu(12, 294, kSolEn - 24, 122, renkRengi(k));
  const SDL_Color yazi = yaziRengi(k);
  yaz(orta, 302, 18, true, yazi, "ÖNCELİKLİ KAZAZEDE", 1);
  std::snprintf(s, sizeof s, "H%02d", e.siraKazazede + 1);
  yaz(orta, 324, 44, true, yazi, s, 1);
  yaz(orta, 384, 18, false, yazi, sebepAdi(e.sebep), 1);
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

// Sol taraf: renklere göre kazazede sayısı, sıradaki kazazede, QR düğmesi.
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

  std::snprintf(s, sizeof s, "%d kazazede", n);
  yaz(16, 446, 18, false, kGri, s);

  yuvarlakKutu(8, kAltDugmeUst, kSolEn - 16, kAltDugmeBoy, kKoyu);
  yaz(kSolEn / 2, kAltDugmeUst + 12, 24, true, kBeyaz, "Olay özeti", 1);
  yaz(kSolEn / 2, kAltDugmeUst + 46, 18, false, kBeyaz, "ATT için QR", 1);
}

// Tablonun "Bilgi" sütunu: alerji varsa turuncu çerçevede, yoksa bilgilerin durumu.
void bilgiSutunu(int orta, int y, const Kazazede& h, Renk renk) {
  const Bilgi& b = h.bilgi;
  // Bakılmamış, mor ya da nabzı olmayan kazazedeye sorulmaz.
  const bool sorulur = h.olculdu && renk != Renk::Mor && h.bulgular.nabizVar != Cevap::Hayir;
  if (alerjiVar(b)) {
    yuvarlakKutu(orta - 48, y - 3, 96, 28, kTuruncu);
    yuvarlakKutu(orta - 46, y - 1, 92, 24, kZemin);
    yaz(orta, y, 18, true, kTuruncu, "ALERJİ", 1);
  } else if (b.konusma == Konusma::Hayir) {
    yaz(orta, y, 18, false, kGri, "konuşamıyor", 1);
  } else if (b.bitti) {
    yaz(orta, y, 18, false, kYesilYazi, "alındı", 1);
  } else if (cevapVar(b)) {
    yaz(orta, y, 18, false, kGri, "yarım", 1);
  } else {
    yaz(orta, y, 18, false, kGri, sorulur ? "alınmadı" : "-", 1);
  }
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
  const int sutun[3] = {kSolEn + 8, 490, 612};
  const int bilgiOrta = 780;
  yaz(sutun[0], 70, 18, false, kGri, "Bileklik");
  yaz(sutun[1], 70, 18, false, kGri, "Nabız");
  yaz(sutun[2], 70, 18, false, kGri, "Oksijen");
  yaz(bilgiOrta, 70, 18, false, kGri, "Bilgi", 1);
  yaz(kEn - 16, 70, 18, false, kGri, "Takip", 2);

  if (n == 0) {
    yaz((kSolEn + kEn) / 2, 270, 28, false, kGri, "Henüz kazazede yok", 1);
    yaz((kSolEn + kEn) / 2, 314, 24, false, kGri, "Bilekliği tak: kazazede burada görünür", 1);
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

    // Uyarı varsa değerlerin altında yazar; değerler biraz yukarı kayar.
    const int uyariX = uyariYazisi(h, d, s, sizeof s) ? sutun[2] : sutun[1];
    const int yDeger = s[0] == '\0' ? y + 11 : y;
    const int uyariEn = yaz(uyariX, y + 28, 18, false, kTuruncu, s);

    // Yaş grubu seçilmeden nabzın sınırları bilinmez: yalnız "yok" renklenir.
    DegerDurumlari durum = degerDurumlari(anlikBulgular(h, simdiMs));
    if (!h.turSecildi && d.nabizVar != Cevap::Hayir) durum.nabiz = Durum::Bilinmiyor;
    nabizYazisi(h, d, s, sizeof s);
    tabloDegeri(sutun[1], yDeger, s, durum.nabiz);
    oksijenYazisi(h, d, s, sizeof s);
    tabloDegeri(sutun[2], yDeger, s, durum.oksijen);
    bilgiSutunu(bilgiOrta, uyariEn > 0 ? y + 3 : y + 13, h, d.renk);
    // Üstte personelin gitme sebebi, altta son bakış.
    const bool simdiBak = kontrolYazisi(canta, e, k, simdiMs, s, sizeof s);
    yaz(kEn - 16, y + 2, 20, simdiBak, simdiBak ? kTuruncu : kBeyaz, s, 2);
    const int dk = sonBakisDk(h, simdiMs);
    if (dk < 0) std::snprintf(s, sizeof s, "hiç bakılmadı");
    else std::snprintf(s, sizeof s, "son bakış %d dk", dk);
    if (uyariX + uyariEn < 865)  // uzun uyarıyla üst üste binmesin
      yaz(kEn - 16, y + 26, 18, false, kGri, s, 2);
    kutu(kSolEn, y + kSatirBoy - 1, kEn - kSolEn, 1, kKoyu);
  }
}

// --- Kazazede ---

// Kayıttaki bir dakikanın grafikte gösterilen değeri: 0 nabız, 1 oksijen.
int grafikDegeri(const DakikaKaydi& d, int hangisi) {
  if (hangisi == 0) return d.nabizYok ? 0 : d.nabiz;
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

// Ölçülen bir değerin durumuna göre rengi (etiketlerdeki gibi).
SDL_Color degerRengi(int v, const Aralik& a) {
  if (v < a.kritikAlt || v > a.kritikUst) return renkRengi(Renk::Kirmizi);
  if (v < a.normalAlt || v > a.normalUst) return renkRengi(Renk::Sari);
  return renkRengi(Renk::Yesil);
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

// Dakikanın grafikteki sütunu: sağda şimdi, solda sure dakika önce.
int grafikX(int dk, int sure) {
  const int sag = kGrafikX1 - 10;  // son nokta kenara taşmasın
  return sag - dk * (sag - kGrafikX0) / sure;
}

// simdiMs'den önceki g.sure dakikanın grafiği, y0 ile y1 arasında. Zemin değerin durumunu
// gösterir: yeşil normal, sarı normal değil, kırmızı kritik. Çizgi dakikaların
// ortalamalarını birleştirir; büyük nokta son değerdir, rengi onun durumudur.
void grafikCiz(const Kazazede& h, uint32_t simdiMs, int y0, int y1, const Grafik& g) {
  char s[16];
  const int x0 = kGrafikX0;
  const int x1 = kGrafikX1;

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

  // Soldaki iki sayı: normal aralığın sınırları; sınır yoksa ölçeğin uçları.
  int altSayi = alt;
  int ustSayi = ust;
  kutu(x0, y0, x1 - x0, y1 - y0, kZemin);
  if (g.sinirVar) {
    altSayi = g.sinir.normalAlt;
    ustSayi = g.sinir.normalUst;
    // Önce hepsi kırmızı, üstüne sarı, onun üstüne yeşil. Oksijenin üst sınırı yok.
    int sariUst = y0;
    int yesilUst = y0;
    if (g.hangisi != 1) {
      sariUst = grafikY(g.sinir.kritikUst, alt, ust, y0, y1);
      yesilUst = grafikY(g.sinir.normalUst, alt, ust, y0, y1);
    }
    const int sariAlt = grafikY(g.sinir.kritikAlt, alt, ust, y0, y1);
    const int yesilAlt = grafikY(g.sinir.normalAlt, alt, ust, y0, y1);
    kutu(x0, y0, x1 - x0, y1 - y0, kKritikBolge);
    kutu(x0, sariUst, x1 - x0, sariAlt - sariUst, kAraBolge);
    kutu(x0, yesilUst, x1 - x0, yesilAlt - yesilUst, kNormalBolge);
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
  // Zaman çizgileri: sürenin üçte biri ve üçte ikisi.
  for (int i = 1; i < 3; ++i) {
    for (int y = y0; y < y1; y += 8) kutu(grafikX(i * g.sure / 3, g.sure), y, 1, 4, kGri);
  }

  bool oncekiVar = false;  // bir önceki dakikanın değeri var
  int son = -1;            // çizilen son değer ve yeri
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
    const int x = grafikX(dk, g.sure);
    const int y = grafikY(v, alt, ust, y0, y1);
    if (oncekiVar) cizgi(ox, oy, x, y, kCizgi);
    if (g.sure == kGrafikDakika) daire(x, y, 3, kCizgi);  // her dakika bir nokta
    else if (!oncekiVar) kutu(x - 1, y - 1, 3, 3, kCizgi);  // tek kalan değer de görünsün
    oncekiVar = true;
    son = v;
    ox = x;
    oy = y;
  }
  if (son >= 0) {
    daire(ox, oy, 8, kBeyaz);
    daire(ox, oy, 6, g.sinirVar ? degerRengi(son, g.sinir) : kGri);
  } else {
    yaz((x0 + x1) / 2, (y0 + y1) / 2 - 11, 18, false, kBeyaz, "Değer yok", 1);
  }
}

// Grafikteki en küçük ve en büyük değer: "84-132 arası". Değer yoksa boş.
void aralikYazisi(const Kazazede& h, uint32_t simdiMs, const Grafik& g, char* s, int boyut) {
  int enAz = -1;
  int enCok = -1;
  for (int i = 0; i < h.gecmis.adet(); ++i) {
    const DakikaKaydi& d = h.gecmis.kayit(i);
    const int v = grafikDegeri(d, g.hangisi);
    if (farkMs(simdiMs, d.bitisMs) / 60000 > g.sure || v < 0) continue;
    if (enAz < 0 || v < enAz) enAz = v;
    if (v > enCok) enCok = v;
  }
  if (enCok < 0) s[0] = '\0';
  else if (enAz == enCok) std::snprintf(s, boyut, "hep %d", enAz);
  else std::snprintf(s, boyut, "en az %d, en çok %d", enAz, enCok);
}

// Bir değerin satırı: solda adı, kendisi ve durumu, sağda grafiği.
constexpr int kDegerBoy = 160;
constexpr int kDegerAra = 166;  // iki satırın üstleri arası
void degerSatiri(const Kazazede& h, uint32_t simdiMs, int y, const char* ad, const char* deger,
                 const char* birim, const char* altYazi, const Grafik& g) {
  char s[32];
  yuvarlakKutu(8, y, kEn - 16, kDegerBoy, kGrafikZemini);
  yaz(24, y + 5, 20, true, kBeyaz, ad);
  aralikYazisi(h, simdiMs, g, s, sizeof s);
  yaz(312, y + 7, 18, false, kGri, s, 2);
  if (std::strcmp(deger, kOlculemedi) == 0) {
    yaz(24, y + 58, 28, true, kTuruncu, deger);
  } else {
    const int en = yaz(24, y + 46, 44, true, kBeyaz, deger);
    if (deger[0] >= '0' && deger[0] <= '9') yaz(24 + en + 8, y + 71, 18, false, kGri, birim);
  }
  yaz(24, y + 124, 18, false, kGri, altYazi);
  grafikCiz(h, simdiMs, y + 6, y + kDegerBoy - 6, g);
}

// Alttaki küçük bilgi: üstte adı, altında değeri. Döner: değerin eni.
int bilgi(int x, const char* ad, const char* s, int boy = 28) {
  yaz(x, kAltDugmeUst + 10, 18, false, kGri, ad);
  return yaz(x, kAltDugmeUst + 36 + (28 - boy) / 2, boy, true, kBeyaz, s);
}

// Grafiklerin altı: her dakikanın triyaj rengi, onun altında zaman; solda zemin renklerinin
// anlamı. son: en sağdaki anın adı.
void grafikAltiCiz(const Kazazede& h, uint32_t simdiMs, int y, int sure, const char* son) {
  char s[32];
  yaz(24, y - 3, 18, false, kGri, "Triyaj rengi, dakika dakika");
  kutu(kGrafikX0, y, kGrafikX1 - kGrafikX0, 16, kKoyu);
  const int en = (kGrafikX1 - 10 - kGrafikX0) / sure;  // bir dakikanın eni
  for (int i = 0; i < h.gecmis.adet(); ++i) {
    const DakikaKaydi& d = h.gecmis.kayit(i);
    const int dk = farkMs(simdiMs, d.bitisMs) / 60000;
    if (dk < 0 || dk >= sure) continue;
    const int x = grafikX(dk, sure);
    kutu(x - en + 10, y, sure == kGrafikDakika ? en - 1 : en + 1, 16, renkRengi(d.renk));
  }

  y += 18;
  kutu(24, y + 4, 16, 14, kNormalBolge);
  yaz(45, y, 18, false, kGri, "normal");
  kutu(118, y + 4, 16, 14, kAraBolge);
  yaz(139, y, 18, false, kGri, "normal değil");
  kutu(262, y + 4, 16, 14, kKritikBolge);
  yaz(283, y, 18, false, kGri, "kritik");
  std::snprintf(s, sizeof s, "%d dk önce", sure);
  yaz(kGrafikX0, y, 18, false, kGri, s);
  std::snprintf(s, sizeof s, "%d dk önce", sure * 2 / 3);
  yaz(grafikX(sure * 2 / 3, sure), y, 18, false, kGri, s, 1);
  std::snprintf(s, sizeof s, "%d dk önce", sure / 3);
  yaz(grafikX(sure / 3, sure), y, 18, false, kGri, s, 1);
  yaz(kGrafikX1, y, 18, false, kGri, son, 2);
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

  bulDugmesi(canta, k, simdiMs);

  // Rengin sebebi.
  switch (d.renk) {
    case Renk::Kirmizi:
      if (d.nabizVar == Cevap::Hayir) std::snprintf(s, sizeof s, "Nabız yok");
      else std::snprintf(s, sizeof s, "Kritik: %s", adimAdi(karar.adim));
      break;
    case Renk::Sari:
      if (durum.nabiz == Durum::Anormal || durum.oksijen == Durum::Anormal) {
        std::snprintf(s, sizeof s, "Normal değil: %s", adimAdi(karar.adim));
      } else {
        std::snprintf(s, sizeof s, "Ölçülemedi: %s", adimAdi(karar.adim));
      }
      break;
    case Renk::Yesil: std::snprintf(s, sizeof s, "İki değer normal"); break;
    case Renk::Mor: std::snprintf(s, sizeof s, "Yaşam belirtisi alınamadı"); break;
    default: std::snprintf(s, sizeof s, h.olculdu || (cikti(d.bileklik) && cikti(d.parmak)) ? "Cihazları kontrol et" : "Ölçülüyor"); break;
  }
  yaz(20, 70, 24, true, kBeyaz, s);
  std::snprintf(s, sizeof s, "Bilek %s · parmak %s", sensorAdi(d.bileklik), sensorAdi(d.parmak));
  yaz(kEn - 20, 74, 18, false, (sorunVar(d.bileklik) || sorunVar(d.parmak)) ? kTuruncu : kGri, s, 2);

  int yer = std::snprintf(s, sizeof s, "Olay:");
  bool oykuVarMi = false;
  for (int i = 0; i < kOykuSayisi; ++i) {
    if (!oykuVar(h, static_cast<Oyku>(i))) continue;
    yer += std::snprintf(s + yer, sizeof s - yer, "%s %s", oykuVarMi ? "," : "", kOlayAdlari[i]);
    oykuVarMi = true;
  }
  if (!oykuVarMi) std::snprintf(s + yer, sizeof s - yer, " işaretlenmedi");
  yaz(20, 98, 18, false, kGri, s);
  if (alerjiVar(h.bilgi)) {
    const int bas = std::snprintf(s, sizeof s, "Alerji: ");
    cevapYazisi(h.bilgi, static_cast<int>(Soru::Alerji), s + bas, sizeof s - bas);
    if (std::strlen(s) > 60) std::snprintf(s, sizeof s, "Alerjisi var: Bilgiler'e dokun");
    yaz(kEn - 20, 98, 18, true, kTuruncu, s, 2);
  }

  // İki değer. Sınırlar ve etiketler renk kuralınınkiler (lib/triyaj); yaş seçilmediyse
  // nabzın sınırları gösterilmez. Değer gelmiyorsa altında son ölçülen yazar.
  const Esikler e;
  const Aralik& nabizSiniri = nabizAraligi(b.yas, e);
  const int etiketX = 312;

  const int y1 = 124;
  nabizYazisi(h, d, s, sizeof s);
  std::snprintf(altYazi, sizeof altYazi, "normal %d-%d", nabizSiniri.normalAlt, nabizSiniri.normalUst);
  if (!h.turSecildi) std::snprintf(altYazi, sizeof altYazi, "yaş grubu seçilmedi");
  if (d.nabiz <= 0 && h.sonNabiz > 0) {
    std::snprintf(altYazi, sizeof altYazi, "son ölçülen %d", h.sonNabiz);
  }
  degerSatiri(h, simdiMs, y1, "Nabız", s, "/dk", altYazi,
              {0, 40, 140, 10, h.turSecildi, nabizSiniri});
  if (h.turSecildi || d.nabizVar == Cevap::Hayir) {
    durumEtiketi(etiketX, y1 + 50, durum.nabiz, d.nabiz, nabizSiniri);
  }

  const int y2 = y1 + kDegerAra;
  oksijenYazisi(h, d, s, sizeof s);
  std::snprintf(altYazi, sizeof altYazi, "normal %%%d ve üstü", e.oksijen.normalAlt);
  if (d.spo2 <= 0 && h.sonOksijen > 0) {
    std::snprintf(altYazi, sizeof altYazi, "son ölçülen %%%d", h.sonOksijen);
  }
  degerSatiri(h, simdiMs, y2, "Oksijen", s, "", altYazi, {1, 80, 100, 10, true, e.oksijen});
  if (d.spo2 > 0) durumEtiketi(etiketX, y2 + 50, durum.oksijen, d.spo2, e.oksijen);

  grafikAltiCiz(h, simdiMs, y2 + kDegerAra, kGrafikDakika, "şimdi");

  // En alt: Bakış düğmesi (yaş, son bakış, nabzın durup durmadığı), bilgiler ve QR düğmeleri.
  yuvarlakKutu(8, kAltDugmeUst, kBakisDugmeEn, kAltDugmeBoy, kKoyu);
  bilgi(24, "Yaş grubu", h.turSecildi ? yasAdi(h.bulgular.yas) : "-", 24);
  const int dk = sonBakisDk(h, simdiMs);
  if (dk < 0) std::snprintf(s, sizeof s, "yok");
  else std::snprintf(s, sizeof s, "%d dk", dk);
  bilgi(182, "Son bakış", s, 24);
  bilgi(290, "Nabzı durdu", h.nabizDurduGoruldu ? "evet" : "hayır", 24);
  yaz(8 + kBakisDugmeEn - 14, kAltDugmeUst + 42, 20, true, kBeyaz, "Bakış ›", 2);
  yuvarlakKutu(kBilgiDugmeX, kAltDugmeUst, kBilgiDugmeEn, kAltDugmeBoy, kMavi);
  yaz(kBilgiDugmeX + kBilgiDugmeEn / 2, kAltDugmeUst + 10, 28, true, kBeyaz, "Bilgiler", 1);
  const int bilgiDk = farkMs(simdiMs, h.bilgi.zamanMs) / 60000;
  if (h.bilgi.konusma == Konusma::Hayir) std::snprintf(s, sizeof s, "konuşamıyor");
  else if (h.bilgi.bitti) std::snprintf(s, sizeof s, "alındı · %d dk önce", bilgiDk);
  else if (cevapVar(h.bilgi)) std::snprintf(s, sizeof s, "yarım kaldı");
  else std::snprintf(s, sizeof s, "alerji, hastalık, ilaç");
  yaz(kBilgiDugmeX + kBilgiDugmeEn / 2, kAltDugmeUst + 48, 18, false, kBeyaz, s, 1);
  const char* yazilar[2][2] = {{"QR", "ATT için"}, {"Yazdır", "kâğıt"}};
  for (int i = 0; i < 2; ++i) {
    const int x = i == 0 ? kQrDugmeX : kYazdirX;
    yuvarlakKutu(x, kAltDugmeUst, kAltKucukEn, kAltDugmeBoy, kKoyu);
    yaz(x + kAltKucukEn / 2, kAltDugmeUst + 10, 28, true, kBeyaz, yazilar[i][0], 1);
    yaz(x + kAltKucukEn / 2, kAltDugmeUst + 48, 18, false, kBeyaz, yazilar[i][1], 1);
  }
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
    else n = kazazedeMetni(canta.kit()[k], canta.kitNo(), k, simdiMs, metin, yer, kQrBuyuk);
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

// --- Fiş (fis.h) ---

// Solda düğmeler, sağda önizleme: fişin iki parçası yan yana, kâğıttaki boyunda.
void fisCiz(const Canta& canta, const EkranSecimi& secim, uint32_t simdiMs) {
  kutu(0, 0, kFisX - 8, kBaslikBoy, kKoyu);
  geriDugmesi(kBeyaz);
  const int orta = (kFisX - 8) / 2;
  yaz(orta, 110, 28, true, kBeyaz, "Önizleme", 1);
  yaz(orta, 160, 18, false, kGri, "Kâğıtta iki parça", 1);
  yaz(orta, 184, 18, false, kGri, "alt alta basılır.", 1);
  yaz(orta, 232, 18, false, kGri, "Sağlık bilgisi içerir,", 1);
  yaz(orta, 256, 18, false, kGri, "isim yazmaz.", 1);
  yaz(orta, 440, 20, true, kTuruncu, secim.yaziciSonucu, 1);
  yuvarlakKutu(8, kAltDugmeUst, kFisX - 24, kAltDugmeBoy, kMavi);
  yaz(orta, kAltDugmeUst + 24, 28, true, kBeyaz, "Yazdır", 1);

  const int ikinci = kFisX + kFisEn + 8;
  kutu(kFisX, 0, kFisEn, kBoy, kBeyaz);
  kutu(ikinci, 0, kFisEn, kBoy, kBeyaz);
  fisUstCiz(r, kFisX, 0, canta, secim.kazazede, simdiMs, secim.deneme);
  fisAltCiz(r, ikinci, 0, canta, secim.kazazede, simdiMs, secim.deneme);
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

// --- Bilgiler (lib/akis/bilgi.h) ---

// Düğme; seçiliyse mavi, beyaz çerçeveli ve işaretli.
void secimDugmesi(int x, int y, int en, int boy, int yaziBoyu, SDL_Color zemin, bool secili,
                  const char* s) {
  if (!secili) {
    yuvarlakKutu(x, y, en, boy, zemin);
    yaz(x + en / 2, y + boy / 2 - yaziBoyu * 6 / 10, yaziBoyu, true, kBeyaz, s, 1);
    return;
  }
  yuvarlakKutu(x, y, en, boy, kBeyaz);
  yuvarlakKutu(x + 3, y + 3, en - 6, boy - 6, kMavi);
  yaz(x + 14, y + boy / 2 - 14, 24, true, kBeyaz, "✓");
  yaz(x + en / 2 + 14, y + boy / 2 - yaziBoyu * 6 / 10, yaziBoyu, true, kBeyaz, s, 1);
}

// Bilgi sayfalarının üstü: numara ve renk büyük yazar, bilgi yanlış kişiye girilmesin.
void bilgiBaslikCiz(const Canta& canta, int k, uint32_t simdiMs) {
  char kod[16];
  const Renk renk = canta.degerler(k, simdiMs).renk;
  kutu(0, 0, kEn, kBaslikBoy, renkRengi(renk));
  geriDugmesi(yaziRengi(renk));
  kazazedeKodu(canta.kitNo(), k, kod, sizeof kod);
  yaz(kEn / 2, 11, 36, true, yaziRengi(renk), kod, 1);
  yaz(kEn - 20, 15, 28, true, yaziRengi(renk), renkAdi(renk), 2);
}

// Personel sorarken çağrı çıktı mı? Bilgi sayfalarında üstte yazar; dokununca tablo açılır.
bool cagriVar(const Canta& canta, uint32_t simdiMs, EkranBilgisi& e) {
  e = canta.ekranBilgisi(simdiMs);
  return e.siraVar;
}

// Sayfanın sorusu, sağda sırası, altında açıklama. Çağrı varsa hepsinin yerinde uyarı.
void soruBaslikCiz(const Canta& canta, uint32_t simdiMs, const char* soru, const char* sag,
                   const char* aciklama) {
  char s[96];
  EkranBilgisi e;
  if (cagriVar(canta, simdiMs, e)) {
    const Renk k = canta.degerler(e.siraKazazede, simdiMs).renk;
    yuvarlakKutu(8, 68, kEn - 16, 80, kTuruncu);
    yuvarlakKutu(20, 82, 116, 52, renkRengi(k));
    std::snprintf(s, sizeof s, "H%02d", e.siraKazazede + 1);
    yaz(78, 87, 36, true, yaziRengi(k), s, 1);
    std::snprintf(s, sizeof s, "ÖNCE BURAYA GİT: %s",
                  e.sebep == Sebep::Sensor ? "cihazını kontrol et" : sebepAdi(e.sebep));
    yaz(152, 76, 24, true, kSiyah, s);
    std::snprintf(s, sizeof s, "%s · girilenler kaydedildi, sonra sürer", soru);
    yaz(152, 112, 18, false, kSiyah, s);
    return;
  }
  yaz(24, 78, 28, true, kBeyaz, soru);
  yaz(kEn - 24, 84, 20, false, kGri, sag, 2);
  yaz(24, 118, 18, false, kGri, aciklama);
}

void bilgiKonusmaCiz(const Canta& canta, int k, uint32_t simdiMs) {
  const Bilgi& b = canta.kit()[k].bilgi;
  bilgiBaslikCiz(canta, k, simdiMs);
  soruBaslikCiz(canta, simdiMs, "Konuşabiliyor mu?", "",
                "Hayır: sorular kapanır, ATT \"konuşamıyor\" yazısını görür.");
  secimDugmesi(16, kEvetHayirUst, 490, kEvetHayirBoy, 44, kKoyu, b.konusma == Konusma::Evet, "Evet");
  secimDugmesi(518, kEvetHayirUst, 490, kEvetHayirBoy, 44, kKoyu, b.konusma == Konusma::Hayir,
               "Hayır");
  yuvarlakKutu(8, kAltDugmeUst, kEn - 16, kAltDugmeBoy, kKoyu);
  yaz(kEn / 2, kAltDugmeUst + 24, 28, true, kBeyaz, "Sonra sor", 1);
}

void bilgiSoruCiz(const Canta& canta, const EkranSecimi& secim, uint32_t simdiMs) {
  char s[32];
  const SoruTanimi& t = soruTanimi(secim.soru);
  const SoruCevabi& c = canta.kit()[secim.kazazede].bilgi.cevap[secim.soru];
  bilgiBaslikCiz(canta, secim.kazazede, simdiMs);
  std::snprintf(s, sizeof s, "Soru %d / %d", secim.soru + 1, kSoruSayisi);
  soruBaslikCiz(canta, simdiMs, t.soru, s,
                t.cok ? "Birden çok seçilebilir. Yanlış basınca aynı düğmeye yeniden bas."
                      : "Yanlış basınca aynı düğmeye yeniden bas.");
  for (int i = 0; i < t.adet; ++i) {
    secimDugmesi(16 + i % 3 * kSecenekAraX, kSecenekUst + i / 3 * kSecenekAraY, kSecenekEn,
                 kSecenekBoy, 24, kKoyu, c.secili[i], t.secenek[i]);
  }
  if (t.yokVar) {
    secimDugmesi(16, kYokUst, 490, kYokBoy, 24, kAcikKoyu, c.durum == SoruDurumu::Yok, "Yok");
  }
  secimDugmesi(518, kYokUst, 490, kYokBoy, 24, kAcikKoyu, c.durum == SoruDurumu::Bilmiyor,
               "Bilmiyor");
  if (secim.duzelt) ikiDugme("", "Tamam");
  else ikiDugme("‹ Önceki", c.durum == SoruDurumu::Sorulmadi ? "Atla ›" : "İleri ›");
}

void bilgiOzetCiz(const Canta& canta, int k, uint32_t simdiMs) {
  char s[256];
  const Bilgi& b = canta.kit()[k].bilgi;
  bilgiBaslikCiz(canta, k, simdiMs);
  EkranBilgisi e;
  if (cagriVar(canta, simdiMs, e)) {
    yuvarlakKutu(8, 68, kEn - 16, 42, kTuruncu);
    std::snprintf(s, sizeof s, "ÖNCE BURAYA GİT: H%02d · %s", e.siraKazazede + 1,
                  e.sebep == Sebep::Sensor ? "cihazını kontrol et" : sebepAdi(e.sebep));
    yaz(kEn / 2, 74, 24, true, kSiyah, s, 1);
  } else {
    yaz(24, 76, 24, true, kBeyaz, "Bilgiler");
    std::snprintf(s, sizeof s, "kazazedenin söylediği · %d dk önce",
                  static_cast<int>(farkMs(simdiMs, b.zamanMs) / 60000));
    yaz(kEn - 24, 80, 18, false, kGri, s, 2);
  }
  for (int i = 0; i < kSoruSayisi; ++i) {
    const int y = kOzetUst + i * kOzetBoy;
    const bool sorulmadi = b.cevap[i].durum == SoruDurumu::Sorulmadi;
    yuvarlakKutu(8, y, kEn - 16, kOzetBoy - 6, kGrafikZemini);
    yaz(24, y + 17, 20, false, kGri, soruTanimi(i).ad);
    cevapYazisi(b, i, s, sizeof s);
    SDL_Color renk = sorulmadi ? kGri : kBeyaz;
    if (i == static_cast<int>(Soru::Alerji) && alerjiVar(b)) renk = kTuruncu;
    // Uzun cevap iki satıra bölünür (virgülden); satır yaklaşık 50 harf alır.
    int harf = 0;
    int bol = -1;
    for (int j = 0; s[j] != '\0'; ++j) {
      if ((s[j] & 0xC0) != 0x80) ++harf;  // Türkçe harfin ikinci baytı sayılmaz
      if (s[j] == ',' && harf < 56) bol = j;
    }
    if (harf <= 38) {
      yaz(210, y + 14, 24, true, renk, s);
    } else if (harf <= 56 || bol < 0) {
      yaz(210, y + 18, 18, true, renk, s);
    } else {
      s[bol] = '\0';
      yaz(210, y + 6, 18, true, renk, s);
      yaz(210, y + 30, 18, true, renk, s + bol + 2);
    }
    yuvarlakKutu(kDuzeltX, y + 7, 150, 44, kKoyu);
    yaz(kDuzeltX + 75, y + 17, 20, true, kBeyaz, "Düzelt", 1);
  }
  yuvarlakKutu(8, kAltDugmeUst, kSilEn, kAltDugmeBoy, kKoyu);
  yaz(8 + kSilEn / 2, kAltDugmeUst + 26, 24, true, kBeyaz, "Hepsini sil", 1);
  yuvarlakKutu(kSilEn + 16, kAltDugmeUst, kEn - kSilEn - 24, kAltDugmeBoy, kMavi);
  yaz(kSilEn + 16 + (kEn - kSilEn - 24) / 2, kAltDugmeUst + 24, 28, true, kBeyaz, "Kaydet", 1);
}

void bilgiSilCiz(const Canta& canta, int k, uint32_t simdiMs) {
  char s[96];
  bilgiBaslikCiz(canta, k, simdiMs);
  yaz(kEn / 2, 130, 36, true, kBeyaz, "Emin misiniz?", 1);
  std::snprintf(s, sizeof s, "H%02d için girilen bütün bilgiler silinecek.", k + 1);
  yaz(kEn / 2, 200, 28, false, kBeyaz, s, 1);
  yaz(kEn / 2, 254, 24, false, kGri, "Nabız ve oksijen kayıtları silinmez.", 1);
  yuvarlakKutu(kEvetX, kEvetUst, kEn - 2 * kEvetX, kEvetBoy, renkRengi(Renk::Kirmizi));
  yaz(kEn / 2, kEvetUst + 23, 28, true, kBeyaz, "Evet, bilgileri sil", 1);
  ikiDugme("Vazgeç", "");
}

// --- Bakış: personel kazazedenin yanında ---

// Bir değerin kutusu: adı, değeri, altında cihazının durumu.
void bakisDegeri(int x, const char* ad, const char* deger, const char* cihaz, SensorDurumu d) {
  char s[48];
  yuvarlakKutu(x, 72, 490, 88, kGrafikZemini);
  yaz(x + 16, 78, 20, true, kBeyaz, ad);
  std::snprintf(s, sizeof s, "%s %s", cihaz, sensorAdi(d));
  yaz(x + 16, 124, 20, false, sorunVar(d) ? kTuruncu : kGri, s);
  if (std::strcmp(deger, kOlculemedi) == 0) yaz(x + 474, 96, 24, true, kTuruncu, deger, 2);
  else yaz(x + 474, 88, 44, true, kBeyaz, deger, 2);
}

// Personel bakarken başka biri kırmızıya döndü ya da nabzı durdu mu?
bool baskasiAcil(const Canta& canta, int k, uint32_t simdiMs, EkranBilgisi& e) {
  return cagriVar(canta, simdiMs, e) && e.siraKazazede != k && acilGit(e.sebep, e.siraRenk);
}

void bakisCiz(const Canta& canta, int k, uint32_t simdiMs) {
  char s[96];
  const Kazazede& h = canta.kit()[k];
  const Degerler d = canta.degerler(k, simdiMs);
  bilgiBaslikCiz(canta, k, simdiMs);
  bulDugmesi(canta, k, simdiMs);

  EkranBilgisi e;
  if (baskasiAcil(canta, k, simdiMs, e)) {
    yuvarlakKutu(8, 72, kEn - 16, 88, kTuruncu);
    std::snprintf(s, sizeof s, "ÖNCE BURAYA GİT: H%02d · %s", e.siraKazazede + 1, sebepAdi(e.sebep));
    yaz(kEn / 2, 82, 28, true, kSiyah, s, 1);
    yaz(kEn / 2, 124, 20, false, kSiyah, "Seçtiklerin kaydedildi, sonra sürer. Tablo için dokun.", 1);
  } else {
    nabizYazisi(h, d, s, sizeof s);
    bakisDegeri(16, "Nabız", s, "Bilek cihazı", d.bileklik);
    oksijenYazisi(h, d, s, sizeof s);
    bakisDegeri(518, "Oksijen", s, "Parmak cihazı", d.parmak);
  }

  yaz(20, kYasUst - 28, 20, true, kBeyaz, "Yaş grubu");
  for (int i = 0; i < 3; ++i) {
    secimDugmesi(16 + i * kSecenekAraX, kYasUst, kSecenekEn, kBakisBoy, 28, kKoyu,
                 h.turSecildi && h.bulgular.yas == kYaslar[i], yasAdi(kYaslar[i]));
  }
  const int en = yaz(20, kOlayUst - 28, 20, true, kBeyaz, "Ne oldu?");
  yaz(32 + en, kOlayUst - 26, 18, false, kGri, "Gördüysen ya da duyduysan seç, zorunlu değil");
  for (int i = 0; i < kOykuSayisi; ++i) {
    secimDugmesi(16 + i % 3 * kSecenekAraX, kOlayUst + i / 3 * kOlayAra, kSecenekEn, kBakisBoy, 24,
                 kKoyu, oykuVar(h, static_cast<Oyku>(i)), kOlayAdlari[i]);
  }

  yuvarlakKutu(8, kAltDugmeUst, kBaktimX - 16, kAltDugmeBoy, kKoyu);
  yaz(kBaktimX / 2, kAltDugmeUst + 24, 28, true, kBeyaz, "Grafikler", 1);
  const int baktimEn = kEn - 8 - kBaktimX;
  const int orta = kBaktimX + baktimEn / 2;
  if (!h.turSecildi) {  // nabzın sınırları yaşa göre değişir
    yuvarlakKutu(kBaktimX, kAltDugmeUst, baktimEn, kAltDugmeBoy, kGrafikZemini);
    yaz(orta, kAltDugmeUst + 26, 24, true, kGri, "Önce yaş grubunu seç", 1);
    return;
  }
  const char* alt = "listeye döner";
  if (!h.olculdu && (d.nabiz < 0 || d.spo2 < 0) && d.nabizVar != Cevap::Hayir) {
    alt = "gelmeyen değer \"ölçülemedi\" yazılır";
  }
  yuvarlakKutu(kBaktimX, kAltDugmeUst, baktimEn, kAltDugmeBoy, kMavi);
  yaz(orta, kAltDugmeUst + 8, 36, true, kBeyaz, "Baktım", 1);
  yaz(orta, kAltDugmeUst + 54, 18, false, kBeyaz, alt, 1);
}

// --- Yeni olay ---

void yeniOlayCiz(const Canta& canta, const EkranSecimi& secim, uint32_t simdiMs) {
  char s[96];
  int liste[kKitBoyu];
  const int n = kullanilanlar(canta, simdiMs, liste);
  kutu(0, 0, kEn, kBaslikBoy, kKoyu);
  geriDugmesi(kBeyaz);
  yaz(kEn / 2, 11, 36, true, kBeyaz, "Yeni olay", 1);
  yuvarlakKutu(kCikisX, 8, kCikisEn, 48, kZemin);
  yaz(kCikisX + kCikisEn / 2, 20, 20, true, kBeyaz, "Çıkış", 1);

  yaz(kEn / 2, 92, 36, true, kBeyaz, "Emin misiniz?", 1);
  std::snprintf(s, sizeof s, "Bu olayda %d kazazede var.", n);
  yaz(kEn / 2, 152, 28, false, kBeyaz, s, 1);
  yaz(kEn / 2, 206, 24, false, kGri, "Nabız, oksijen ve renkler arşive yazılır.", 1);
  yaz(kEn / 2, 240, 24, false, kGri, "Tablo boşalır. Alerji, hastalık gibi bilgiler silinir.", 1);
  yaz(kEn / 2, 288, 24, false, kTuruncu, "Bileklikler kazazedelerden çıkarılmış olmalı.", 1);

  yuvarlakKutu(kEvetX, kEvetUst, kEn - 2 * kEvetX, kEvetBoy, renkRengi(Renk::Kirmizi));
  yaz(kEn / 2, kEvetUst + 23, 28, true, kBeyaz, "Evet, yeni olay başlat", 1);
  if (secim.arsivHatasi) {
    yaz(kEn / 2, kEvetUst + kEvetBoy + 24, 24, true, kTuruncu,
        "Arşiv yazılamadı: yeni olay başlamadı.", 1);
  }

  ikiDugme("Vazgeç", "Eski olaylar");
}

// --- Çıkış ---

void cikisCiz(const EkranSecimi& secim) {
  kutu(0, 0, kEn, kBaslikBoy, kKoyu);
  geriDugmesi(kBeyaz);
  yaz(kEn / 2, 11, 36, true, kBeyaz, "Çıkış", 1);

  yaz(kEn / 2, 92, 36, true, kBeyaz, "Emin misiniz?", 1);
  yaz(kEn / 2, 152, 28, false, kBeyaz, "Program kapanır, masaüstü açılır.", 1);
  if (secim.deneme) {
    yaz(kEn / 2, 206, 24, false, kGri, "Deneme biter. Gerçek kayıtlar değişmez.", 1);
  } else {
    yaz(kEn / 2, 206, 24, false, kGri, "Kayıtlar silinmez.", 1);
    yaz(kEn / 2, 256, 24, true, kTuruncu, "Takip durur: renkler yenilenmez, uyarı gitmez.", 1);
  }

  yuvarlakKutu(kEvetX, kEvetUst, kEn - 2 * kEvetX, kEvetBoy, renkRengi(Renk::Kirmizi));
  yaz(kEn / 2, kEvetUst + 23, 28, true, kBeyaz, "Evet, programı kapat", 1);
  ikiDugme("Vazgeç", "");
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
    std::snprintf(s, sizeof s, "%d dk sürdü", o.dakika);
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

// Bir dakikanın değeri (grafikDegeri) yazı olarak: "88", "yok" ya da "ölçülemedi".
void dakikaYazisi(const Kazazede& h, int hangisi, char* s, int boyut) {
  const int son = sonDakika(h);
  const int v = son >= 0 ? grafikDegeri(h.gecmis.kayit(son), hangisi) : -1;
  if (v < 0) std::snprintf(s, boyut, "%s", kOlculemedi);
  else if (v == 0) std::snprintf(s, boyut, "yok");
  else std::snprintf(s, boyut, hangisi == 1 ? "%%%d" : "%d", v);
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
  std::snprintf(s, sizeof s, "%d kazazede · %d dk sürdü", o.kazazede, o.dakika);
  yaz(kSolEn / 2, 376, 18, false, kGri, s, 1);
  yaz(kSolEn / 2, 440, 18, false, kGri, "Grafik için satıra dokun", 1);

  const int sutun[4] = {kSolEn + 8, 510, 660, kEn - 16};
  const char* adlar[4] = {"Bileklik", "Nabız", "Oksijen", "Yaş"};
  for (int i = 0; i < 4; ++i) yaz(sutun[i], 70, 18, false, kGri, adlar[i], i == 3 ? 2 : 0);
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
    for (int j = 0; j < 2; ++j) {
      dakikaYazisi(h, j, s, sizeof s);
      tabloDegeri(sutun[j + 1], y + 11, s, Durum::Bilinmiyor);
    }
    yaz(sutun[3], y + 13, 20, false, kGri, h.turSecildi ? yasAdi(h.bulgular.yas) : "-", 2);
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
  const Aralik sinirlar[2] = {nabizAraligi(h.bulgular.yas, e), e.oksijen};
  const char* adlar[2] = {"Nabız", "Oksijen"};
  const Grafik grafikler[2] = {{0, 40, 140, 10, h.turSecildi, sinirlar[0], sure},
                               {1, 80, 100, 10, true, sinirlar[1], sure}};
  for (int j = 0; j < 2; ++j) {
    dakikaYazisi(h, j, s, sizeof s);
    if (j == 1) std::snprintf(altYazi, sizeof altYazi, "normal %%%d ve üstü", sinirlar[j].normalAlt);
    else if (!h.turSecildi) std::snprintf(altYazi, sizeof altYazi, "yaş grubu seçilmedi");
    else std::snprintf(altYazi, sizeof altYazi, "normal %d-%d", sinirlar[j].normalAlt, sinirlar[j].normalUst);
    degerSatiri(h, eskiSonMs, 124 + j * kDegerAra, adlar[j], s, j == 1 ? "" : "/dk", altYazi,
                grafikler[j]);
  }
  grafikAltiCiz(h, eskiSonMs, 124 + 2 * kDegerAra, sure, "olayın sonu");

  yuvarlakKutu(8, kAltDugmeUst, kEn - 16, kAltDugmeBoy, kGrafikZemini);
  bilgi(24, "Yaş grubu", h.turSecildi ? yasAdi(h.bulgular.yas) : "-");
  bilgi(300, "Nabzı durdu mu", h.nabizDurduGoruldu ? "evet" : "hayır");
}

// Bilgi sayfalarını açar: kalınan yerden. Tamamlandıysa özeti gösterir.
void bilgiAc(EkranSecimi& secim, const Canta& canta, int k) {
  const Bilgi& b = canta.kit()[k].bilgi;
  secim.kazazede = k;
  secim.duzelt = false;
  secim.soru = b.kalinan;
  if (b.konusma != Konusma::Evet) secim.sayfa = MerkezSayfasi::BilgiKonusma;
  else if (b.bitti || b.kalinan >= kSoruSayisi) secim.sayfa = MerkezSayfasi::BilgiOzet;
  else secim.sayfa = MerkezSayfasi::BilgiSoru;
}

// Sorular arasında gezer. Hamilelik yalnız yetişkine sorulur.
void soruyaGit(EkranSecimi& secim, Canta& canta, int adim) {
  secim.soru += adim;
  const Kazazede& h = canta.kit()[secim.kazazede];
  if (secim.soru == static_cast<int>(Soru::Hamilelik) && h.bulgular.yas != Yas::Yetiskin) {
    secim.soru += adim;
  }
  if (secim.soru < 0) {
    secim.sayfa = MerkezSayfasi::BilgiKonusma;
    return;
  }
  canta.bilgi(secim.kazazede).kalinan = secim.soru;
  if (secim.soru >= kSoruSayisi) secim.sayfa = MerkezSayfasi::BilgiOzet;
}

// x, y bu kutunun içinde mi?
bool icinde(int x, int y, int x0, int y0, int en, int boy) {
  return x >= x0 && x < x0 + en && y >= y0 && y < y0 + boy;
}

void bilgiDokunuldu(EkranSecimi& secim, Canta& canta, int x, int y, uint32_t simdiMs) {
  const int k = secim.kazazede;
  Bilgi& b = canta.bilgi(k);
  const bool altta = y >= kAltDugmeUst;
  EkranBilgisi e;
  const int uyariAlt = secim.sayfa == MerkezSayfasi::BilgiOzet ? 110 : 148;
  if (secim.sayfa != MerkezSayfasi::BilgiSil && icinde(x, y, 0, kBaslikBoy, kEn, uyariAlt - kBaslikBoy)) {
    if (cagriVar(canta, simdiMs, e)) secim.sayfa = MerkezSayfasi::Tablo;  // çağrı uyarısı
    return;
  }

  if (secim.sayfa == MerkezSayfasi::BilgiKonusma) {
    if (icinde(x, y, 16, kEvetHayirUst, 490, kEvetHayirBoy)) {
      konusmaYaz(b, true, simdiMs);
      if (b.kalinan >= kSoruSayisi) b.kalinan = 0;
      secim.soru = b.kalinan;
      secim.sayfa = MerkezSayfasi::BilgiSoru;
    } else if (icinde(x, y, 518, kEvetHayirUst, 490, kEvetHayirBoy)) {
      konusmaYaz(b, false, simdiMs);
      secim.sayfa = MerkezSayfasi::Tablo;
    } else if (altta) {
      canta.bilgiErtele(k);
      secim.sayfa = MerkezSayfasi::Tablo;
    }
  } else if (secim.sayfa == MerkezSayfasi::BilgiSoru) {
    const SoruTanimi& t = soruTanimi(secim.soru);
    for (int i = 0; i < t.adet; ++i) {
      if (icinde(x, y, 16 + i % 3 * kSecenekAraX, kSecenekUst + i / 3 * kSecenekAraY, kSecenekEn,
                 kSecenekBoy)) {
        secenekDokun(b, secim.soru, i, simdiMs);
      }
    }
    if (t.yokVar && icinde(x, y, 16, kYokUst, 490, kYokBoy)) {
      durumDokun(b, secim.soru, SoruDurumu::Yok, simdiMs);
    } else if (icinde(x, y, 518, kYokUst, 490, kYokBoy)) {
      durumDokun(b, secim.soru, SoruDurumu::Bilmiyor, simdiMs);
    } else if (altta && secim.duzelt) {
      if (x >= kEn / 2) secim.sayfa = MerkezSayfasi::BilgiOzet;
    } else if (altta) {
      soruyaGit(secim, canta, x < kEn / 2 ? -1 : 1);
    }
  } else if (secim.sayfa == MerkezSayfasi::BilgiOzet) {
    const int satir = (y - kOzetUst) / kOzetBoy;
    if (altta && x < kSilEn + 12) {
      secim.sayfa = MerkezSayfasi::BilgiSil;
    } else if (altta) {
      if (cevapVar(b)) b.bitti = true;
      else canta.bilgiErtele(k);  // hiçbir şey sorulmadı: sonra yeniden sorulur
      secim.sayfa = MerkezSayfasi::Tablo;
    } else if (y >= kOzetUst && satir < kSoruSayisi && x >= kDuzeltX) {
      secim.soru = satir;
      secim.duzelt = true;
      secim.sayfa = MerkezSayfasi::BilgiSoru;
    }
  } else if (icinde(x, y, kEvetX, kEvetUst, kEn - 2 * kEvetX, kEvetBoy)) {  // BilgiSil: "Evet"
    b = Bilgi{};
    secim.sayfa = MerkezSayfasi::Kazazede;
  } else if (altta && x < kEn / 2) {
    secim.sayfa = MerkezSayfasi::BilgiOzet;  // vazgeçildi
  }
}

// Kazazede açılır: personelin bakması gerekiyorsa Bakış, gerekmiyorsa grafikler.
void kazazedeAc(EkranSecimi& secim, const Canta& canta, int k, uint32_t simdiMs) {
  SiraOgesi sira;
  secim.kazazede = k;
  secim.sayfa = gidilmeli(canta.kit()[k], simdiMs, sira) ? MerkezSayfasi::Bakis
                                                        : MerkezSayfasi::Kazazede;
}

void bakisDokunuldu(EkranSecimi& secim, Canta& canta, int x, int y, uint32_t simdiMs) {
  const int k = secim.kazazede;
  EkranBilgisi e;
  if (y < kYasUst - 30) {  // acil çağrı uyarısı
    if (baskasiAcil(canta, k, simdiMs, e)) secim.sayfa = MerkezSayfasi::Tablo;
    return;
  }
  for (int i = 0; i < 3; ++i) {
    if (icinde(x, y, 16 + i * kSecenekAraX, kYasUst, kSecenekEn, kBakisBoy)) canta.yasSec(k, kYaslar[i]);
  }
  for (int i = 0; i < kOykuSayisi; ++i) {
    if (icinde(x, y, 16 + i % 3 * kSecenekAraX, kOlayUst + i / 3 * kOlayAra, kSecenekEn, kBakisBoy)) {
      canta.olayDokun(k, static_cast<Oyku>(i));
    }
  }
  if (y < kAltDugmeUst) return;
  if (x < kBaktimX - 4) {
    secim.sayfa = MerkezSayfasi::Kazazede;
  } else if (canta.kit()[k].turSecildi) {
    canta.bakildi(k, simdiMs);
    secim.sayfa = MerkezSayfasi::Tablo;
  }
}

bool bilgiSayfasi(MerkezSayfasi s) {
  return s == MerkezSayfasi::BilgiKonusma || s == MerkezSayfasi::BilgiSoru ||
         s == MerkezSayfasi::BilgiOzet || s == MerkezSayfasi::BilgiSil;
}

}  // namespace

bool yaziTipleriniAc(const char* normal, const char* kalin) {
  if (!fisYaziTipleriniAc(normal, kalin)) return false;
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
  if (secim.sayfa != MerkezSayfasi::Tablo && farkMs(simdiMs, secim.dokunmaMs) > kKapanmaMs) {
    secim.sayfa = MerkezSayfasi::Tablo;  // gizlilik: uzun süre dokunulmadı
  }
  // Önce bütün pencere silinir: pencerenin boyu değişirse kenarda eski görüntü kalmasın.
  SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
  SDL_RenderClear(r);
  kutu(0, 0, kEn, kBoy, kZemin);
  if (secim.sayfa == MerkezSayfasi::Bakis) bakisCiz(canta, secim.kazazede, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::Kazazede) kazazedeCiz(canta, secim.kazazede, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::Qr) qrCiz(canta, secim.kazazede, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::Fis) fisCiz(canta, secim, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::BilgiKonusma) bilgiKonusmaCiz(canta, secim.kazazede, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::BilgiSoru) bilgiSoruCiz(canta, secim, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::BilgiOzet) bilgiOzetCiz(canta, secim.kazazede, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::BilgiSil) bilgiSilCiz(canta, secim.kazazede, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::YeniOlay) yeniOlayCiz(canta, secim, simdiMs);
  else if (secim.sayfa == MerkezSayfasi::Cikis) cikisCiz(secim);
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
    if (secim.attGeldi) std::snprintf(s, sizeof s, "ATT geldi: Olay özeti'ne dokun");
    yaz(kDenemeX + kDenemeEn / 2, 32, 18, false, kSiyah, s, 1);
  } else if (secim.deneme) {
    yuvarlakKutu(140, 12, 270, 40, kTuruncu);
    yaz(275, 20, 20, true, kSiyah, "DENEME · ÖRNEK VERİ", 1);
  }
}

void bilekligeBasildi(EkranSecimi& secim, int kazazede, uint32_t simdiMs) {
  if (secim.sayfa != MerkezSayfasi::Tablo) return;
  secim.sayfa = MerkezSayfasi::Bakis;
  secim.kazazede = kazazede;
  secim.dokunmaMs = simdiMs;
  secim.dugmeyleAcildi = true;
}

void dokunuldu(EkranSecimi& secim, Canta& canta, int x, int y, uint32_t simdiMs) {
  // Sayfa o anda bileklikten açıldıysa parmak hâlâ tabloya dokunuyordu: yok sayılır.
  const bool yokSay = secim.dugmeyleAcildi && farkMs(simdiMs, secim.dokunmaMs) < 1000;
  secim.dugmeyleAcildi = false;
  if (yokSay) return;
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
    const EkranBilgisi e = canta.ekranBilgisi(simdiMs);
    if (icinde(x, y, 8, 290, kSolEn - 16, 130)) {  // sıradaki iş
      if (e.siraVar) kazazedeAc(secim, canta, e.siraKazazede, simdiMs);
      else if (e.baskaSor && y >= 362) canta.baskaYok(simdiMs);
      else if (e.bilgiKazazede >= 0) bilgiAc(secim, canta, e.bilgiKazazede);
      return;
    }
    int liste[kKitBoyu];
    const int n = kullanilanlar(canta, simdiMs, liste);
    const int satir = (y - kSatirUst) / kSatirBoy;
    if (x >= kSolEn && y >= kSatirUst && satir < n) {
      kazazedeAc(secim, canta, liste[satir], simdiMs);
    }
  } else if (secim.sayfa == MerkezSayfasi::Kazazede) {
    if (geri) {
      secim.sayfa = MerkezSayfasi::Tablo;
    } else if (bulDokunuldu(secim, canta, x, y, simdiMs)) {
      return;
    } else if (altta && x >= kYazdirX) {
      secim.sayfa = MerkezSayfasi::Fis;
      secim.yaziciSonucu = "";
    } else if (altta && x >= kQrDugmeX) {
      secim.sayfa = MerkezSayfasi::Qr;
      qrKazazede = -2;
    } else if (altta && x >= kBilgiDugmeX && x < kBilgiDugmeX + kBilgiDugmeEn) {
      bilgiAc(secim, canta, secim.kazazede);
    } else if (altta && x < 8 + kBakisDugmeEn) {
      secim.sayfa = MerkezSayfasi::Bakis;
    }
  } else if (secim.sayfa == MerkezSayfasi::Bakis) {
    if (geri) secim.sayfa = MerkezSayfasi::Tablo;  // seçilenler kayıtlı
    else if (!bulDokunuldu(secim, canta, x, y, simdiMs)) bakisDokunuldu(secim, canta, x, y, simdiMs);
  } else if (secim.sayfa == MerkezSayfasi::Fis) {
    if (geri) secim.sayfa = MerkezSayfasi::Kazazede;
    else if (altta && x < kFisX - 16) secim.yazdir = true;
  } else if (bilgiSayfasi(secim.sayfa)) {
    if (geri) secim.sayfa = MerkezSayfasi::Kazazede;  // girilenler kayıtlı
    else bilgiDokunuldu(secim, canta, x, y, simdiMs);
  } else if (secim.sayfa == MerkezSayfasi::YeniOlay) {
    if (altta && x >= kEn / 2) {
      eskiAdet = arsivListele(eskiNolar);
      secim.eskiYaprak = 0;
      eskiYaprakAc(canta, 0, simdiMs);
      secim.sayfa = MerkezSayfasi::EskiOlaylar;
    } else if (geri || altta) {
      secim.sayfa = MerkezSayfasi::Tablo;  // vazgeçildi
    } else if (y < kBaslikBoy && x >= kCikisX && x < kCikisX + kCikisEn) {
      secim.sayfa = MerkezSayfasi::Cikis;
    } else if (y >= kEvetUst && y < kEvetUst + kEvetBoy && x >= kEvetX &&
               x < kEn - kEvetX) {
      secim.yeniOlay = true;
    }
  } else if (secim.sayfa == MerkezSayfasi::Cikis) {
    if (geri) {
      secim.sayfa = MerkezSayfasi::YeniOlay;
    } else if (altta && x < kEn / 2) {
      secim.sayfa = MerkezSayfasi::Tablo;  // vazgeçildi
    } else if (y >= kEvetUst && y < kEvetUst + kEvetBoy && x >= kEvetX &&
               x < kEn - kEvetX) {
      secim.cikis = true;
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
