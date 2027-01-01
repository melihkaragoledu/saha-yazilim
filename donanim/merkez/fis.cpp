// Fişin çizimi. Kurallar fis.h dosyasının başında.

#include "fis.h"

#include <SDL_ttf.h>

#include <cstdio>
#include <cstring>

#include "kayit.h"
#include "qr.h"

namespace {

constexpr int kBoySayisi = 4;
const int kBoylar[kBoySayisi] = {20, 24, 36, 44};
TTF_Font* yaziTipi[2][kBoySayisi] = {};  // [0 normal, 1 kalın][boy]

const SDL_Color kSiyah = {0, 0, 0, 255};
const SDL_Color kBeyaz = {255, 255, 255, 255};

SDL_Renderer* r = nullptr;  // fisUstCiz ve fisAltCiz verir
int sol = 0;                // parçanın sol kenarı

void kutu(int x, int y, int en, int boy, SDL_Color c = kSiyah) {
  SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
  SDL_Rect k = {sol + x, y, en, boy};
  SDL_RenderFillRect(r, &k);
}

// Yazı. x fişin sol kenarından; y yazının üstü. hiza: 0 x'ten başlar, 1 x ortasında, 2 x'te
// biter. ciz false ise yalnız ölçülür. Döner: yazının eni.
int yaz(int x, int y, int boy, bool kalin, const char* s, int hiza = 0, SDL_Color c = kSiyah,
        bool ciz = true) {
  if (s[0] == '\0') return 0;
  int sec = 0;
  for (int i = 0; i < kBoySayisi; ++i) {
    if (kBoylar[i] == boy) sec = i;
  }
  SDL_Surface* yuzey = TTF_RenderUTF8_Blended(yaziTipi[kalin ? 1 : 0][sec], s, c);
  if (yuzey == nullptr) return 0;
  const int en = yuzey->w;
  if (ciz) {
    SDL_Texture* doku = SDL_CreateTextureFromSurface(r, yuzey);
    SDL_Rect yer = {sol + x, y, yuzey->w, yuzey->h};
    if (hiza == 1) yer.x -= en / 2;
    if (hiza == 2) yer.x -= en;
    SDL_RenderCopy(r, doku, nullptr, &yer);
    SDL_DestroyTexture(doku);
  }
  SDL_FreeSurface(yuzey);
  return en;
}

// Uzun yazı: kelimelerden bölünür, sığdığı kadar satıra yazılır. Döner: son satırın altı.
int satirlarYaz(int y, bool kalin, const char* s, SDL_Color c = kSiyah, bool ciz = true) {
  const int boy = 20;
  char satir[240] = "";
  while (s[0] != '\0') {
    int kelime = static_cast<int>(std::strcspn(s, " "));
    char yeni[500];  // satir, boşluk ve kelime; satıra sığdığı denetlendikten sonra kopyalanır
    std::snprintf(yeni, sizeof yeni, "%s%s%.*s", satir, satir[0] == '\0' ? "" : " ", kelime, s);
    if (satir[0] != '\0' && yaz(0, 0, boy, kalin, yeni, 0, c, false) > kFisEn - 16) {
      yaz(8, y, boy, kalin, satir, 0, c, ciz);
      y += 24;
      std::snprintf(satir, sizeof satir, "%.*s", kelime, s);
    } else {
      std::snprintf(satir, sizeof satir, "%.*s", static_cast<int>(sizeof satir) - 1, yeni);
    }
    s += kelime;
    while (s[0] == ' ') ++s;
  }
  yaz(8, y, boy, kalin, satir, 0, c, ciz);
  return y + 24;
}

// Siyah bantta beyaz yazı. Döner: bandın altı.
int bant(int y, const char* s) {
  const int son = satirlarYaz(y + 4, true, s, kBeyaz, false) + 4;
  kutu(0, y, kFisEn, son - y);
  satirlarYaz(y + 4, true, s, kBeyaz);
  return son;
}

const char* renkAdi(Renk k) {
  switch (k) {
    case Renk::Kirmizi: return "KIRMIZI";
    case Renk::Sari: return "SARI";
    case Renk::Yesil: return "YEŞİL";
    case Renk::Mor: return "MOR";
    default: return "BELİRSİZ";
  }
}

const char* yasAdi(const Kazazede& h) {
  if (!h.turSecildi) return "seçilmedi";
  switch (h.bulgular.yas) {
    case Yas::Cocuk: return "çocuk";
    case Yas::Bebek: return "bebek";
    default: return "yetişkin";
  }
}

const char* kOlayAdlari[kOykuSayisi] = {"düşme", "kafa çarpması", "bayılma", "enkaz altı", "yanık"};

// Bir değerin kutusu: üstte adı, altında kendisi; ölçülemediyse varsa son ölçülen.
void degerKutusu(int x, int y, const char* ad, const char* deger, bool olculdu, const char* son) {
  const int en = 188;
  kutu(x, y, en, 76);
  kutu(x + 2, y + 2, en - 4, 72, kBeyaz);
  yaz(x + 10, y + 5, 20, false, ad);
  if (olculdu) {
    yaz(x + 10, y + 28, 36, true, deger);
  } else {
    yaz(x + 10, y + 28, 20, true, deger);
    yaz(x + 10, y + 50, 20, false, son);
  }
}

// Kayıttaki bir dakikanın grafikte gösterilen değeri; nabız yoksa 0 (tabletteki gibi).
int grafikDegeri(const DakikaKaydi& d, bool nabiz) {
  if (nabiz) return d.nabizYok ? 0 : d.nabiz;
  return d.spo2;
}

int kacDk(const DakikaKaydi& d, uint32_t simdiMs) { return farkMs(simdiMs, d.bitisMs) / 60000; }

// Grafiğin süresi: ilk kayıttan şimdiye, dakika. Kayıt yoksa 0.
int olcumSuresi(const Kazazede& h, uint32_t simdiMs) {
  if (h.gecmis.adet() == 0) return 0;
  const int dk = kacDk(h.gecmis.kayit(0), simdiMs);
  return dk < 5 ? 5 : dk;  // ilk dakikalarda noktalar kenara yığılmasın
}

// 3 nokta kalın çizgi, soldan sağa.
void cizgi(int x1, int y1, int x2, int y2) {
  if (x2 <= x1) x2 = x1 + 1;
  int onceki = y1;
  for (int x = x1; x <= x2; ++x) {
    const int y = y1 + (y2 - y1) * (x - x1) / (x2 - x1);
    const int ust = y < onceki ? y : onceki;
    const int alt = y < onceki ? onceki : y;
    kutu(x, ust - 1, 1, alt - ust + 3);
    onceki = y;
  }
}

constexpr int kGrafikX0 = 48;  // solunda sayılar
constexpr int kGrafikBoy = 104;

// Ölçümün başından beri bir değerin grafiği. Kesikli çizgiler normal aralığın sınırları.
// Değer gelmeyen dakikada çizgi kopar. Döner: grafiğin altı.
int grafik(const Kazazede& h, uint32_t simdiMs, int y, bool nabiz, bool sinirVar,
           const Aralik& sinir) {
  char s[48];
  const int sure = olcumSuresi(h, simdiMs);
  int enAz = -1;
  int enCok = -1;
  for (int i = 0; i < h.gecmis.adet(); ++i) {
    const int v = grafikDegeri(h.gecmis.kayit(i), nabiz);
    if (v < 0) continue;
    if (enAz < 0 || v < enAz) enAz = v;
    if (v > enCok) enCok = v;
  }
  yaz(8, y, 20, true, nabiz ? "Nabız" : "Oksijen");
  if (enCok < 0) std::snprintf(s, sizeof s, "ölçülen değer yok");
  else if (enCok == 0) std::snprintf(s, sizeof s, "nabız hep yok");
  else if (enAz == enCok) std::snprintf(s, sizeof s, "hep %d", enAz);
  else std::snprintf(s, sizeof s, "en az %d, en çok %d", enAz, enCok);
  yaz(kFisEn - 8, y, 20, false, s, 2);
  y += 26;

  // Ölçek: bütün değerleri ve sınırları içine alır.
  int alt = nabiz ? 40 : 85;
  int ust = nabiz ? 140 : 100;
  if (sinirVar && nabiz && sinir.normalUst + 20 > ust) ust = sinir.normalUst + 20;
  while (enAz >= 0 && enAz < alt) alt -= 5;
  while (enCok > ust) ust += 5;
  const int alan = kGrafikBoy - 16;  // üstte ve altta 8 nokta boşluk
  auto yeri = [&](int v) { return y + 8 + (ust - v) * alan / (ust - alt); };

  kutu(kGrafikX0, y, kFisEn - kGrafikX0, kGrafikBoy);
  kutu(kGrafikX0 + 2, y + 2, kFisEn - kGrafikX0 - 4, kGrafikBoy - 4, kBeyaz);
  const int cizgiler[2] = {sinir.normalAlt, sinir.normalUst};
  for (int i = 0; i < 2; ++i) {
    if (!sinirVar || (!nabiz && i == 1)) continue;  // oksijenin üst sınırı yok
    const int cy = yeri(cizgiler[i]);
    for (int x = kGrafikX0 + 4; x < kFisEn - 8; x += 10) kutu(x, cy, 5, 1);
    std::snprintf(s, sizeof s, "%d", cizgiler[i]);
    yaz(kGrafikX0 - 4, cy - 12, 20, false, s, 2);
  }

  const int x1 = kFisEn - 8;
  bool oncekiVar = false;
  int ox = 0;
  int oy = 0;
  for (int i = 0; i < h.gecmis.adet(); ++i) {
    const DakikaKaydi& d = h.gecmis.kayit(i);
    const int dk = kacDk(d, simdiMs);
    const int v = grafikDegeri(d, nabiz);
    if (dk < 0 || v < 0) {
      oncekiVar = false;
      continue;
    }
    const int nx = x1 - dk * (x1 - kGrafikX0 - 8) / sure;
    const int ny = yeri(v);
    if (oncekiVar) cizgi(ox, oy, nx, ny);
    else kutu(nx - 1, ny - 1, 3, 3);
    oncekiVar = true;
    ox = nx;
    oy = ny;
  }
  if (oncekiVar) kutu(ox - 4, oy - 4, 9, 9);  // son değer
  return y + kGrafikBoy;
}

// QR'ın boyu en çok bu kadar; kareler en az 3 nokta (0,375 mm) olur.
constexpr int kQrEnFazla = 330;

int qrCiz(int y, const Canta& canta, int k, uint32_t simdiMs, bool deneme) {
  static char metin[kQrEnFazlaBayt + 1];
  static uint8_t resim[kQrResimBayt];
  int bas = 0;
  if (deneme) bas = std::snprintf(metin, sizeof metin, "DENEME · ÖRNEK VERİ\n\n");
  const int n = kazazedeMetni(canta.kit()[k], canta.kitNo(), k, simdiMs, metin + bas,
                              static_cast<int>(sizeof metin) - bas, kQrKucuk);
  if (n <= 0 || !qrResmiYap(metin, resim)) {
    yaz(kFisEn / 2, y, 20, false, "QR hazırlanamadı", 1);
    return y + 24;
  }
  const int kenar = qrcodegen_getSize(resim);
  const int kare = kQrEnFazla / (kenar + 8);  // çevresinde 4 kare boşluk (QR standardı)
  const int x0 = (kFisEn - kenar * kare) / 2;
  const int y0 = y + 4 * kare;
  for (int j = 0; j < kenar; ++j) {
    for (int i = 0; i < kenar; ++i) {
      if (qrcodegen_getModule(resim, i, j)) kutu(x0 + i * kare, y0 + j * kare, kare, kare);
    }
  }
  return y + (kenar + 8) * kare;
}

}  // namespace

bool fisYaziTipleriniAc(const char* normal, const char* kalin) {
  for (int i = 0; i < kBoySayisi; ++i) {
    yaziTipi[0][i] = TTF_OpenFont(normal, kBoylar[i]);
    yaziTipi[1][i] = TTF_OpenFont(kalin, kBoylar[i]);
    if (yaziTipi[0][i] == nullptr || yaziTipi[1][i] == nullptr) return false;
  }
  return true;
}

int fisUstCiz(SDL_Renderer* cizici, int x, int y, const Canta& canta, int k, uint32_t simdiMs,
              bool deneme) {
  r = cizici;
  sol = x;
  const int ilkY = y;
  char s[64];
  char son[40];
  const Kazazede& h = canta.kit()[k];
  const Degerler d = canta.degerler(k, simdiMs);
  const Bulgular b = anlikBulgular(h, simdiMs);

  y += 4;
  if (deneme) y = bant(y, "DENEME · ÖRNEK VERİ") + 2;
  kazazedeKodu(canta.kitNo(), k, s, sizeof s);
  yaz(kFisEn / 2, y, 44, true, s, 1);
  y += 54;
  // Kâğıtta renk yok: adı büyük yazılır.
  kutu(0, y, kFisEn, 58);
  yaz(kFisEn / 2, y + 3, 44, true, renkAdi(d.renk), 1, kBeyaz);
  y += 64;

  son[0] = '\0';
  if (d.nabizVar == Cevap::Hayir) std::snprintf(s, sizeof s, "yok");
  else if (d.nabiz > 0) std::snprintf(s, sizeof s, "%d/dk", d.nabiz);
  else std::snprintf(s, sizeof s, "ölçülemedi");
  if (h.sonNabiz > 0) std::snprintf(son, sizeof son, "son ölçülen %d", h.sonNabiz);
  degerKutusu(0, y, "Nabız", s, d.nabiz > 0 || d.nabizVar == Cevap::Hayir, son);
  son[0] = '\0';
  if (d.spo2 > 0) std::snprintf(s, sizeof s, "%%%d", d.spo2);
  else std::snprintf(s, sizeof s, "ölçülemedi");
  if (h.sonOksijen > 0) std::snprintf(son, sizeof son, "son ölçülen %%%d", h.sonOksijen);
  degerKutusu(196, y, "Oksijen", s, d.spo2 > 0, son);
  y += 82;

  const Esikler e;
  y = grafik(h, simdiMs, y, true, h.turSecildi, nabizAraligi(b.yas, e)) + 4;
  y = grafik(h, simdiMs, y, false, true, e.oksijen) + 2;
  const int sure = olcumSuresi(h, simdiMs);
  if (sure == 0) {
    yaz(kGrafikX0, y, 20, false, "henüz kayıt yok");
  } else {
    // Yer dolunca en eski dakikalar silinir (akis.h): o zaman baş, ölçümün başı değildir.
    const bool bastan = h.gecmis.toplam() <= h.gecmis.adet();
    std::snprintf(s, sizeof s, "%d dk önce%s", sure, bastan ? " (ilk ölçüm)" : "");
    yaz(kGrafikX0, y, 20, false, s);
    yaz(kFisEn - 8, y, 20, false, "şimdi", 2);
  }
  y += 26;
  yaz(8, y, 20, false, "- - -  normal aralığın sınırı");
  return y + 26 - ilkY;
}

int fisAltCiz(SDL_Renderer* cizici, int x, int y, const Canta& canta, int k, uint32_t simdiMs,
              bool deneme) {
  r = cizici;
  sol = x;
  const int ilkY = y;
  char s[240];
  const Kazazede& h = canta.kit()[k];

  y += 4;
  if (alerjiVar(h.bilgi)) {  // en önemlisi: siyah bantta
    const int bas = std::snprintf(s, sizeof s, "ALERJİ: ");
    cevapYazisi(h.bilgi, static_cast<int>(Soru::Alerji), s + bas, static_cast<int>(sizeof s) - bas);
    y = bant(y, s) + 4;
  }
  std::snprintf(s, sizeof s, "Yaş grubu: %s", yasAdi(h));
  y = satirlarYaz(y, false, s);
  int yer = std::snprintf(s, sizeof s, "Olay:");
  bool var = false;
  for (int i = 0; i < kOykuSayisi; ++i) {
    if (!oykuVar(h, static_cast<Oyku>(i))) continue;
    yer += std::snprintf(s + yer, sizeof s - yer, "%s %s", var ? "," : "", kOlayAdlari[i]);
    var = true;
  }
  if (var) y = satirlarYaz(y, false, s);
  if (h.bilgi.konusma == Konusma::Hayir) y = satirlarYaz(y, true, "Konuşamıyor");
  for (int i = 0; i < kSoruSayisi; ++i) {
    if (h.bilgi.cevap[i].durum == SoruDurumu::Sorulmadi) continue;
    if (i == static_cast<int>(Soru::Alerji) && alerjiVar(h.bilgi)) continue;  // üstte yazıldı
    const int bas = std::snprintf(s, sizeof s, "%s: ", soruTanimi(i).ad);
    cevapYazisi(h.bilgi, i, s + bas, static_cast<int>(sizeof s) - bas);
    y = satirlarYaz(y, false, s);
  }
  if (!cevapVar(h.bilgi) && h.bilgi.konusma != Konusma::Hayir) {
    y = satirlarYaz(y, false, "Alerji, hastalık, ilaç: sorulmadı");
  }

  y = qrCiz(y, canta, k, simdiMs, deneme);
  yaz(kFisEn / 2, y - 4, 20, false, "Telefon kamerasıyla okutun", 1);
  y += 28;
  yaz(8, y, 20, false, "Yazdırılma saati:");  // elle yazılır
  kutu(204, y + 22, 172, 1);
  y = satirlarYaz(y + 34, false, "Değerler yazdırıldığı andakidir, sonra değişmiş olabilir.");
  return y + 4 - ilkY;
}
