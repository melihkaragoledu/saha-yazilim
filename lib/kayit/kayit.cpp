// Kayıt ve QR. Biçimler kayit.h dosyasının başında.

#include "kayit.h"

#include <cstdarg>
#include <cstdio>

#include "sira.h"

namespace {

// --- Bayt biçimi ---

// Sayı: -1 (yok) 255 olur; büyük değer 254'te kesilir.
uint8_t bayt(int v) {
  if (v < 0) return 255;
  if (v > 254) return 254;
  return v;
}

int deger(uint8_t b) {
  if (b == 255) return -1;
  return b;
}

// Evet/hayır: 1 ya da 0.
uint8_t evetHayir(bool b) {
  if (b) return 1;
  return 0;
}

// Bir dakikanın baytları bozuk değil mi: evet/hayır 0 ya da 1, renk 0-4.
bool dakikaGecerli(const uint8_t p[kDakikaBayt]) {
  return p[2] <= 1 && p[3] <= static_cast<int>(Renk::Belirsiz);
}

// 4 baytlık sayı (zaman): 256'lık basamaklar, küçük basamak önce (ör. 300 = 44 + 1 × 256).
void yaz32(uint8_t* p, uint32_t v) {
  for (int i = 0; i < 4; ++i) {
    p[i] = static_cast<uint8_t>(v % 256);
    v = v / 256;
  }
}

uint32_t oku32(const uint8_t* p) {
  uint32_t v = 0;
  for (int i = 3; i >= 0; --i) v = v * 256 + p[i];
  return v;
}

// b, a'dan hemen sonraki dakika mı?
bool ardisik(const DakikaKaydi& a, const DakikaKaydi& b) {
  return b.bitisMs - a.bitisMs == static_cast<uint32_t>(kDakikaMs);
}

// Bilgiler (bilgi.h), kBilgiBayt bayt; biçimi kayit.h'de.
void bilgiPaketle(const Bilgi& b, uint8_t* p) {
  p[0] = static_cast<uint8_t>(b.konusma);
  p[1] = evetHayir(b.bitti);
  p[2] = bayt(b.ertelendi);
  p[3] = bayt(b.kalinan);
  yaz32(p + 4, b.zamanMs);
  for (int i = 0; i < kSoruSayisi; ++i) {
    int toplam = 0;
    int d = 1;  // seçeneğin değeri: 1, 2, 4, 8...
    for (int j = 0; j < kSecenekEnFazla; ++j) {
      if (b.cevap[i].secili[j]) toplam += d;
      d = d * 2;
    }
    p[8 + 3 * i] = static_cast<uint8_t>(b.cevap[i].durum);
    p[9 + 3 * i] = static_cast<uint8_t>(toplam % 256);
    p[10 + 3 * i] = static_cast<uint8_t>(toplam / 256);
  }
}

// Döner: baytlar bozuk değil mi. b her durumda doldurulur.
bool bilgiCoz(const uint8_t* p, Bilgi& b) {
  if (p[0] > static_cast<int>(Konusma::Hayir) || p[1] > 1 || p[3] > kSoruSayisi) return false;
  b.konusma = static_cast<Konusma>(p[0]);
  b.bitti = p[1] == 1;
  b.ertelendi = p[2];
  b.kalinan = p[3];
  b.zamanMs = oku32(p + 4);
  for (int i = 0; i < kSoruSayisi; ++i) {
    if (p[8 + 3 * i] > static_cast<int>(SoruDurumu::Secildi)) return false;
    SoruCevabi& c = b.cevap[i];
    c.durum = static_cast<SoruDurumu>(p[8 + 3 * i]);
    int toplam = p[9 + 3 * i] + p[10 + 3 * i] * 256;
    // Seçenek yalnız "seçildi" durumunda ve en az bir tane olur.
    if ((toplam > 0) != (c.durum == SoruDurumu::Secildi)) return false;
    for (int j = 0; j < soruTanimi(i).adet; ++j) {
      c.secili[j] = toplam % 2 == 1;
      toplam = toplam / 2;
    }
    if (toplam > 0) return false;  // olmayan seçenek
  }
  return true;
}

// --- Yazı ---

// Yazıyı sırayla ekler; yer yetmezse sonuc() -1 olur.
class Yazici {
 public:
  Yazici(char* yazi, int boyut) : yazi_(yazi), boyut_(boyut) {
    if (boyut_ > 0) yazi_[0] = '\0';
  }

  void ekle(const char* bicim, ...);  // printf gibi: ekle("Nabız %d", 80)

  int sonuc() const { return n_; }

 private:
  char* yazi_;
  int boyut_;
  int n_ = 0;
};

void Yazici::ekle(const char* bicim, ...) {
  if (n_ < 0) return;
  const int kalan = boyut_ - n_;
  if (kalan <= 0) {
    n_ = -1;
    return;
  }
  va_list a;
  va_start(a, bicim);
  const int y = std::vsnprintf(yazi_ + n_, static_cast<size_t>(kalan), bicim, a);
  va_end(a);
  if (y < 0 || y >= kalan) {
    n_ = -1;
    return;
  }
  n_ += y;
}

const char* renkAdi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return "KIRMIZI";
    case Renk::Sari: return "SARI";
    case Renk::Yesil: return "YEŞİL";
    case Renk::Mor: return "MOR";
    default: return "BELİRSİZ";
  }
}

// Telefonda renkli görünen daire. Göstermeyen eski telefonda yanındaki renk adı okunur.
const char* renkDairesi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return "🔴";
    case Renk::Sari: return "🟡";
    case Renk::Yesil: return "🟢";
    case Renk::Mor: return "🟣";
    default: return "⚪";
  }
}

const char* adimAdi(Adim a) {
  switch (a) {
    case Adim::Dolasim: return "nabız";
    case Adim::Oksijen: return "oksijen";
    default: return "-";
  }
}

const char* yasAdi(Yas y) {
  switch (y) {
    case Yas::Cocuk: return "çocuk";
    case Yas::Bebek: return "bebek";
    default: return "yetişkin";
  }
}

const char* kOykuAdi[kOykuSayisi] = {"düşme", "kafa çarpması", "bayılma", "enkaz altında kalma",
                                     "yanık"};

// "yok", "88" (birimle: "88/dk") ya da "ölçülemedi".
void nabizYaz(char* s, int boyut, Cevap var, int hiz, bool birim) {
  if (var == Cevap::Hayir) {
    std::snprintf(s, static_cast<size_t>(boyut), "yok");
  } else if (hiz >= 0 && birim) {
    std::snprintf(s, static_cast<size_t>(boyut), "%d/dk", hiz);
  } else if (hiz >= 0) {
    std::snprintf(s, static_cast<size_t>(boyut), "%d", hiz);
  } else {
    std::snprintf(s, static_cast<size_t>(boyut), "ölçülemedi");
  }
}

// Oksijen: "%97" ya da "ölçülemedi".
void spo2Yaz(char* s, int boyut, int spo2) {
  if (spo2 >= 0) {
    std::snprintf(s, static_cast<size_t>(boyut), "%%%d", spo2);
  } else {
    std::snprintf(s, static_cast<size_t>(boyut), "ölçülemedi");
  }
}

// ATT'nin sırasındaki yer, küçük olan önce. Mor en üstte yazılır (karar ATT'nin), sonra
// kırmızı, belirsiz, sarı, yeşil. Kırmızıların içinde önce şu an nabzı olmayan,
// sonra nabzı bir kez durmuş olan, sonra ötekiler.
int attYeri(const Kazazede& k, const Bulgular& b, Renk renk) {
  if (renk == Renk::Mor) return 0;
  if (renk == Renk::Kirmizi) {
    if (b.nabizVar == Cevap::Hayir) return 1;
    if (k.nabizDurduGoruldu) return 2;
    return 3;
  }
  return 4 + renkSirasi(renk);
}

// Kayıt kaç dakika önce bitti.
int kacDkOnce(const DakikaKaydi& d, uint32_t simdiMs) {
  return static_cast<int>(farkMs(simdiMs, d.bitisMs) / kDakikaMs);
}

// Kazazede kaç dakikadır mor: sondan geriye, kesintisiz mor dakikalar. Kayıt yoksa 0.
int morDakikasi(const Kazazede& k, uint32_t simdiMs) {
  int dk = 0;
  for (int i = k.gecmis.adet() - 1; i >= 0; --i) {
    const DakikaKaydi& d = k.gecmis.kayit(i);
    if (d.renk != Renk::Mor) break;
    dk = kacDkOnce(d, simdiMs);
  }
  return dk;
}

// Cihazın hâli, değer ölçülemeyince yazılır. Neden ölçülemediği yorumlanmaz: takılı cihaz
// soğuk elde ya da zayıf dolaşımda da ölçemeyebilir.
const char* cihazYazisi(SensorDurumu d) {
  switch (d) {
    case SensorDurumu::BagliDegil: return "cihaz takılmadı";
    case SensorDurumu::TemasYok: return "cihaz takılı değil";
    case SensorDurumu::Kayip: return "cihazla bağlantı yok";
    case SensorDurumu::Okuyor: return "cihaz takılı, ölçüyor";
    default: return "cihaz takılı, sinyal yok";
  }
}

bool cihazSorunu(SensorDurumu d) {
  return d == SensorDurumu::BagliDegil || d == SensorDurumu::TemasYok || d == SensorDurumu::Kayip;
}

// "Nabız: yok · cihaz takılı (son ölçülen 52)"
void nabizSatiri(Yazici& y, const Kazazede& k, const Bulgular& b, uint32_t simdiMs) {
  char s[20];
  nabizYaz(s, sizeof s, b.nabizVar, b.nabizHizi, true);
  y.ekle("Nabız: %s", s);
  if (b.nabizHizi < 0) {
    const SensorDurumu bilek = bilekDurumu(k, simdiMs);
    const SensorDurumu parmak = k.parmak.durum(simdiMs);
    const bool takili = !cihazSorunu(bilek) || !cihazSorunu(parmak);  // biri takılıysa yeter
    if (b.nabizVar == Cevap::Hayir && takili) y.ekle(" · cihaz takılı");
    else y.ekle(" · %s", cihazYazisi(cihazSorunu(parmak) ? bilek : parmak));
    if (k.sonNabiz > 0) y.ekle(" (son ölçülen %d)", k.sonNabiz);
  }
  y.ekle("\n");
}

// "Oksijen: ölçülemedi · cihaz takılı değil (son ölçülen %97)". Oksijen nabız atışından
// ölçülür: nabız yoksa ölçülemez, bu cihaz arızası değildir.
void oksijenSatiri(Yazici& y, const Kazazede& k, const Bulgular& b, uint32_t simdiMs) {
  char s[20];
  spo2Yaz(s, sizeof s, b.spo2);
  y.ekle("Oksijen: %s", s);
  if (b.spo2 < 0) {
    const SensorDurumu parmak = k.parmak.durum(simdiMs);
    if (b.nabizVar == Cevap::Hayir && !cihazSorunu(parmak)) y.ekle(" · nabız olmadığı için");
    else y.ekle(" · %s", cihazYazisi(parmak));
    if (k.sonOksijen > 0) y.ekle(" (son ölçülen %%%d)", k.sonOksijen);
  }
  y.ekle("\n");
}

// Bir dakikanın satırı: "10 dk önce 🟡 nabız 96, oksijen %94". Değerler o
// dakikanın ortalaması.
void dakikaSatiri(Yazici& y, const char* zaman, const DakikaKaydi& d) {
  char nabiz[20], spo2[20];
  nabizYaz(nabiz, sizeof nabiz, d.nabizYok ? Cevap::Hayir : Cevap::Evet, d.nabiz, false);
  spo2Yaz(spo2, sizeof spo2, d.spo2);
  y.ekle("%s %s nabız %s, oksijen %s\n", zaman, renkDairesi(d.renk), nabiz, spo2);
}

// Son 30 dakikadan beş an: 30, 20, 10 ve 5 dakika önce ve son dakika. Kaydı olmayan an
// yazılmaz.
void degisimYaz(Yazici& y, const Gecmis& g, uint32_t simdiMs) {
  const int anlar[4] = {30, 20, 10, 5};
  char zaman[24];
  y.ekle("\nDEĞİŞİM (1 dakikalık ortalamalar)\n");
  for (int a = 0; a < 4; ++a) {
    for (int i = 0; i < g.adet() - 1; ++i) {
      if (kacDkOnce(g.kayit(i), simdiMs) != anlar[a]) continue;
      std::snprintf(zaman, sizeof zaman, "%d dk önce", anlar[a]);
      dakikaSatiri(y, zaman, g.kayit(i));
      break;
    }
  }
  const DakikaKaydi& son = g.kayit(g.adet() - 1);
  const int dk = kacDkOnce(son, simdiMs);
  std::snprintf(zaman, sizeof zaman, "%d dk önce", dk);
  dakikaSatiri(y, dk <= 0 ? "Son dakika" : zaman, son);
}

// Renk son 30 dakikada ne zaman değişti; en çok son üç değişim, eskiden yeniye:
// "Renk: 27 dk önce SARI, 9 dk önce KIRMIZI oldu".
void renkDegisimiYaz(Yazici& y, const Gecmis& g, uint32_t simdiMs) {
  int degisen[3];  // yeniden eskiye
  int n = 0;
  for (int i = g.adet() - 1; i > 0 && n < 3; --i) {
    if (kacDkOnce(g.kayit(i), simdiMs) > kGrafikDakika) break;
    if (g.kayit(i).renk == g.kayit(i - 1).renk) continue;
    degisen[n] = i;
    ++n;
  }
  if (n == 0) return;
  y.ekle("Renk:");
  for (int j = n - 1; j >= 0; --j) {
    const DakikaKaydi& d = g.kayit(degisen[j]);
    const int dk = kacDkOnce(d, simdiMs);
    if (dk > 0) y.ekle(" %d dk önce", dk);
    else y.ekle(" az önce");
    y.ekle(" %s%s", renkAdi(d.renk), j > 0 ? "," : " oldu\n");
  }
}

}  // namespace

int kazazedeKodu(int kitNo, int bileklik, char* yazi, int boyut) {
  if (kitNo < 1 || kitNo > 999 || bileklik < 0 || bileklik > 98) return -1;
  Yazici y(yazi, boyut);
  y.ekle("%03d-H%02d", kitNo, bileklik + 1);
  return y.sonuc();
}

// --- Kalıcı bellek ---

void dakikaPaketle(const DakikaKaydi& d, uint8_t p[kDakikaBayt]) {
  p[0] = bayt(d.nabiz);
  p[1] = bayt(d.spo2);
  p[2] = evetHayir(d.nabizYok);
  p[3] = static_cast<uint8_t>(d.renk);
}

DakikaKaydi dakikaCoz(const uint8_t p[kDakikaBayt], uint32_t bitisMs) {
  DakikaKaydi d;
  d.bitisMs = bitisMs;
  d.nabiz = deger(p[0]);
  d.spo2 = deger(p[1]);
  d.nabizYok = p[2] == 1;
  d.renk = static_cast<Renk>(p[3]);
  return d;
}

int kazazedePaketle(const Kazazede& k, uint8_t* veri, int boyut, bool bilgiVar) {
  const Gecmis& g = k.gecmis;
  int parca = 0;
  for (int i = 0; i < g.adet(); ++i) {
    if (i == 0 || !ardisik(g.kayit(i - 1), g.kayit(i))) ++parca;
  }
  const int uzunluk = kBaslikBayt + parca * kParcaBaslikBayt + g.adet() * kDakikaBayt;
  if (uzunluk > boyut) return -1;

  const Bulgular& b = k.bulgular;
  veri[0] = kKayitSurumu;
  veri[1] = evetHayir(k.turSecildi);
  veri[2] = evetHayir(k.olculdu);
  veri[3] = evetHayir(k.nabizDurduGoruldu);
  veri[4] = static_cast<uint8_t>(b.yas);
  veri[5] = evetHayir(k.bakistaNabizYok) + 2 * evetHayir(k.nabizVardi) +
            4 * evetHayir(k.bilekSorunuGoruldu) + 8 * evetHayir(k.parmakSorunuGoruldu) +
            16 * evetHayir(k.nabizsizUzun);
  veri[6] = k.oyku;
  veri[7] = static_cast<uint8_t>(k.bakisRengi);
  yaz32(veri + 8, k.sonBakisMs);
  veri[12] = parca;
  bilgiPaketle(bilgiVar ? k.bilgi : Bilgi{}, veri + 13);

  int yer = kBaslikBayt;  // sıradaki baytın yeri
  int adetYeri = 0;       // sürmekte olan parçanın dakika sayısının yeri
  for (int i = 0; i < g.adet(); ++i) {
    const DakikaKaydi& d = g.kayit(i);
    if (i == 0 || !ardisik(g.kayit(i - 1), d)) {  // yeni parça
      yaz32(veri + yer, d.bitisMs);
      adetYeri = yer + 4;
      veri[adetYeri] = 0;
      yer += kParcaBaslikBayt;
    }
    ++veri[adetYeri];
    dakikaPaketle(d, veri + yer);
    yer += kDakikaBayt;
  }
  return uzunluk;
}

bool kazazedeCoz(const uint8_t* veri, int uzunluk, Kazazede& k, uint32_t kaydirMs) {
  if (uzunluk < kBaslikBayt || veri[0] != kKayitSurumu || k.gecmis.adet() != 0) return false;
  // Her bayt kendi aralığında olmalı.
  for (int i = 1; i <= 3; ++i) {
    if (veri[i] > 1) return false;  // evet/hayır
  }
  if (veri[4] > static_cast<int>(Yas::Bebek) || veri[5] > 31 ||
      veri[6] > kOykuEnFazla || veri[7] > static_cast<int>(Renk::Belirsiz)) {
    return false;
  }

  Bilgi bilgi;
  if (!bilgiCoz(veri + 13, bilgi)) return false;
  // Önce parçalar denetlenir: veri bozuksa k'ye dokunulmaz.
  const int parca = veri[12];
  int yer = kBaslikBayt;
  int toplam = 0;
  for (int i = 0; i < parca; ++i) {
    if (uzunluk - yer < kParcaBaslikBayt) return false;
    const int adet = veri[yer + 4];
    toplam += adet;
    if (adet == 0 || toplam > Gecmis::kKapasite) return false;
    yer += kParcaBaslikBayt;
    if (uzunluk - yer < adet * kDakikaBayt) return false;
    for (int j = 0; j < adet; ++j) {
      if (!dakikaGecerli(veri + yer)) return false;
      yer += kDakikaBayt;
    }
  }
  if (yer != uzunluk) return false;

  k.turSecildi = veri[1] == 1;
  k.olculdu = veri[2] == 1;
  k.nabizDurduGoruldu = veri[3] == 1;
  k.bulgular.yas = static_cast<Yas>(veri[4]);
  k.bakistaNabizYok = veri[5] % 2 == 1;
  k.nabizVardi = (veri[5] / 2) % 2 == 1;
  k.bilekSorunuGoruldu = (veri[5] / 4) % 2 == 1;
  k.parmakSorunuGoruldu = (veri[5] / 8) % 2 == 1;
  k.nabizsizUzun = (veri[5] / 16) % 2 == 1;
  k.oyku = veri[6];
  k.bakisRengi = static_cast<Renk>(veri[7]);
  k.sonBakisMs = oku32(veri + 8) + kaydirMs;
  k.bilgi = bilgi;
  k.bilgi.zamanMs += kaydirMs;

  yer = kBaslikBayt;
  for (int i = 0; i < parca; ++i) {
    uint32_t bitisMs = oku32(veri + yer) + kaydirMs;
    const int adet = veri[yer + 4];
    yer += kParcaBaslikBayt;
    for (int j = 0; j < adet; ++j) {
      k.gecmis.ekle(dakikaCoz(veri + yer, bitisMs));
      bitisMs += static_cast<uint32_t>(kDakikaMs);
      yer += kDakikaBayt;
    }
  }
  return true;
}

// --- Kalıcı bellekteki dosya ---

namespace {

// Baytları dosyaya yazar, toplama ekler. Döner: hepsi yazıldı mı.
bool dosyayaYaz(FILE* f, const uint8_t* veri, int n, uint32_t& toplam) {
  for (int i = 0; i < n; ++i) toplam += veri[i];
  return std::fwrite(veri, 1, n, f) == static_cast<size_t>(n);
}

// Dosyadan n bayt okur, toplama ekler. Döner: hepsi okundu mu.
bool dosyadanOku(FILE* f, uint8_t* veri, int n, uint32_t& toplam) {
  if (std::fread(veri, 1, n, f) != static_cast<size_t>(n)) return false;
  for (int i = 0; i < n; ++i) toplam += veri[i];
  return true;
}

// "<dosya>.yeni". Döner: ad sığdı mı.
bool yeniAdi(const char* dosya, char yeni[kDosyaAdiEnFazla]) {
  const int n = std::snprintf(yeni, kDosyaAdiEnFazla, "%s.yeni", dosya);
  return n > 0 && n < kDosyaAdiEnFazla;
}

// Dosyayı baştan sona okur. yukle false ise yalnız denetler: sürüm, kit, kazazede sayısı,
// her kayıt ve sondaki toplam. yukle true ise kayıtları, zamanlarını simdiMs'ye göre
// kaydırarak kit'e de yazar (önce denetlenmiş olmalı). Döner: dosya sağlam mı.
bool dosyaOku(const char* ad, Kazazede kit[], int adet, int kitNo, uint32_t simdiMs,
              bool yukle) {
  FILE* f = std::fopen(ad, "rb");
  if (f == nullptr) return false;
  static uint8_t veri[kKayitEnFazlaBayt];
  // Kayıt önce bunda denenir. static: ESP32'nin küçük yığınına konmaz.
  static Kazazede deneme;
  uint32_t toplam = 0;
  uint8_t bas[8] = {};
  bool tamam = dosyadanOku(f, bas, 8, toplam);
  tamam = tamam && bas[0] == kDosyaSurumu && bas[1] + bas[2] * 256 == kitNo && bas[3] == adet;
  // Kaydın yazıldığı an yüklemenin anı olur (bkz. kayit.h, "Saat").
  const uint32_t kaydirMs = simdiMs - oku32(bas + 4);
  for (int i = 0; i < adet && tamam; ++i) {
    uint8_t u[2] = {};
    tamam = dosyadanOku(f, u, 2, toplam);
    const int n = u[0] + u[1] * 256;
    tamam = tamam && n <= kKayitEnFazlaBayt && dosyadanOku(f, veri, n, toplam);
    deneme = Kazazede();
    tamam = tamam && kazazedeCoz(veri, n, deneme);
    if (tamam && yukle) tamam = kazazedeCoz(veri, n, kit[i], kaydirMs);
  }
  uint8_t son[2] = {};
  uint32_t bos = 0;
  tamam = tamam && dosyadanOku(f, son, 2, bos);
  tamam = tamam && son[0] + son[1] * 256 == static_cast<int>(toplam % 65536);
  tamam = tamam && std::fgetc(f) == EOF;  // sonda fazla bayt yok
  std::fclose(f);
  return tamam;
}

}  // namespace

bool kitKaydet(const Kazazede kit[], int adet, int kitNo, uint32_t simdiMs, const char* dosya,
               bool bilgiVar) {
  if (adet < 0 || adet > 255 || kitNo < 0 || kitNo > 65535) return false;
  char yeni[kDosyaAdiEnFazla];
  if (!yeniAdi(dosya, yeni)) return false;
  FILE* f = std::fopen(yeni, "wb");
  if (f == nullptr) return false;
  static uint8_t veri[kKayitEnFazlaBayt];
  uint32_t toplam = 0;
  uint8_t bas[8] = {kDosyaSurumu, static_cast<uint8_t>(kitNo % 256),
                    static_cast<uint8_t>(kitNo / 256), static_cast<uint8_t>(adet)};
  yaz32(bas + 4, simdiMs);
  bool tamam = dosyayaYaz(f, bas, 8, toplam);
  for (int i = 0; i < adet && tamam; ++i) {
    const int n = kazazedePaketle(kit[i], veri, kKayitEnFazlaBayt, bilgiVar);
    const uint8_t u[2] = {static_cast<uint8_t>(n % 256), static_cast<uint8_t>(n / 256)};
    tamam = n >= 0 && dosyayaYaz(f, u, 2, toplam) && dosyayaYaz(f, veri, n, toplam);
  }
  const uint8_t son[2] = {static_cast<uint8_t>(toplam % 256),
                          static_cast<uint8_t>((toplam / 256) % 256)};
  uint32_t bos = 0;
  tamam = tamam && dosyayaYaz(f, son, 2, bos);
  if (std::fclose(f) != 0) tamam = false;
  if (!tamam) {
    std::remove(yeni);  // yarım dosya bırakılmaz; eski dosya duruyor
    return false;
  }
  // Yeni dosya tamam: eskinin yerine konur. Tablette (Linux) eski dosya önce silinmez:
  // elektrik tam o anda kesilirse eskisi ya da yenisi durur. Windows dolu adın üstüne
  // koymaz; orada eskisi silinip yeniden denenir.
  if (std::rename(yeni, dosya) == 0) return true;
  std::remove(dosya);
  return std::rename(yeni, dosya) == 0;
}

bool arsivAdiBul(char ad[kDosyaAdiEnFazla]) {
  for (int i = 1; i <= kArsivEnFazla; ++i) {
    std::snprintf(ad, kDosyaAdiEnFazla, "olay_%03d.bin", i);
    FILE* f = std::fopen(ad, "rb");
    if (f == nullptr) return true;  // bu adla dosya yok
    std::fclose(f);
  }
  return false;
}

bool kitYukle(Kazazede kit[], int adet, int kitNo, uint32_t simdiMs, const char* dosya) {
  for (int i = 0; i < adet; ++i) {
    if (kit[i].gecmis.adet() != 0) return false;  // kit boş değil
  }
  char yeni[kDosyaAdiEnFazla];
  if (!yeniAdi(dosya, yeni)) return false;
  // Önce sağlam mı diye okunur, sonra yüklenir: bozuk dosya kit'e yarım yazılmaz.
  if (dosyaOku(yeni, kit, adet, kitNo, simdiMs, false)) {
    return dosyaOku(yeni, kit, adet, kitNo, simdiMs, true);
  }
  if (dosyaOku(dosya, kit, adet, kitNo, simdiMs, false)) {
    return dosyaOku(dosya, kit, adet, kitNo, simdiMs, true);
  }
  return false;
}

int arsivListele(int no[kArsivEnFazla]) {
  int n = 0;
  char ad[kDosyaAdiEnFazla];
  for (int i = kArsivEnFazla; i >= 1; --i) {
    std::snprintf(ad, kDosyaAdiEnFazla, "olay_%03d.bin", i);
    FILE* f = std::fopen(ad, "rb");
    if (f == nullptr) continue;
    std::fclose(f);
    no[n] = i;
    ++n;
  }
  return n;
}

bool arsivOku(int no, Kazazede kit[], int adet, int kitNo, uint32_t simdiMs) {
  for (int i = 0; i < adet; ++i) kit[i] = Kazazede();
  char ad[kDosyaAdiEnFazla];
  std::snprintf(ad, kDosyaAdiEnFazla, "olay_%03d.bin", no);
  return kitYukle(kit, adet, kitNo, simdiMs, ad);
}

int sonDakika(const Kazazede& k) {
  for (int i = k.gecmis.adet() - 1; i >= 0; --i) {
    if (k.gecmis.kayit(i).renk != Renk::Belirsiz) return i;
  }
  return -1;
}

Renk sonRenk(const Kazazede& k) {
  const int i = sonDakika(k);
  return i >= 0 ? k.gecmis.kayit(i).renk : k.bakisRengi;
}

// --- QR metinleri ---

int olayOzeti(const Kazazede kazazedeler[], int adet, int kitNo, uint32_t simdiMs, char* yazi,
              int boyut) {
  if (adet < 0 || adet > kOzetEnFazla || kitNo < 1 || kitNo > 999) return -1;

  // Kullanılan bileklikler ATT sırasıyla: her yeni bileklik, kendinden sonra gelenler bir
  // sağa kaydırılarak yerine konur. Yeri aynı olanlar bileklik numarasıyla kalır.
  int sira[kOzetEnFazla];
  Renk renk[kOzetEnFazla];
  int yer[kOzetEnFazla];
  int n = 0;
  for (int i = 0; i < adet; ++i) {
    if (!kullanimda(kazazedeler[i], simdiMs)) continue;
    renk[i] = kazazedeKarari(kazazedeler[i], simdiMs).renk;
    yer[i] = attYeri(kazazedeler[i], anlikBulgular(kazazedeler[i], simdiMs), renk[i]);
    int j = n;
    while (j > 0 && yer[i] < yer[sira[j - 1]]) {
      sira[j] = sira[j - 1];
      --j;
    }
    sira[j] = i;
    ++n;
  }

  Yazici y(yazi, boyut);
  y.ekle("TRİYAJ-360 · Kit %03d\n", kitNo);
  if (n == 0) {
    y.ekle("Henüz kazazede yok\n");
    return y.sonuc();
  }
  y.ekle("%d kazazede\nDeğerler: QR oluştuğu andaki son ölçümler\n", n);

  bool yildizVar = false;
  int no = 0;  // öncelik sırasındaki yer

  for (int s = 0; s < n; ++s) {
    const int i = sira[s];
    // Rengin ilk kazazedesi: önce rengin başlığı, kaç kazazede olduğuyla.
    if (s == 0 || renk[i] != renk[sira[s - 1]]) {
      int sayi = 0;
      for (int j = 0; j < n; ++j) {
        if (renk[sira[j]] == renk[i]) ++sayi;
      }
      if (renk[i] != Renk::Mor && no == 0) y.ekle("\nKAZAZEDE ÖNCELİK SIRASI\n");
      else y.ekle("\n");
      y.ekle("%s %s (%d)\n", renkDairesi(renk[i]), renkAdi(renk[i]), sayi);
      if (renk[i] == Renk::Mor) y.ekle("Yaşam belirtisi alınamadı, önceliğine ATT karar verir\n");
    }

    const Kazazede& k = kazazedeler[i];
    const Bulgular b = anlikBulgular(k, simdiMs);
    if (renk[i] == Renk::Mor) {  // nabız yok; değer yerine kaç dakikadır böyle olduğu
      y.ekle("H%02d", i + 1);
      if (b.yas != Yas::Yetiskin) y.ekle(" %s", yasAdi(b.yas));
      const int dk = morDakikasi(k, simdiMs);
      if (dk > 0) y.ekle(", %d dakikadır", dk);
      if (alerjiVar(k.bilgi)) y.ekle(" · ALERJİ VAR");
      y.ekle("\n");
      continue;
    }
    ++no;
    char nabiz[20], spo2[20];
    nabizYaz(nabiz, sizeof nabiz, b.nabizVar, b.nabizHizi, false);
    spo2Yaz(spo2, sizeof spo2, b.spo2);
    y.ekle("%d. H%02d", no, i + 1);
    if (k.nabizDurduGoruldu && b.nabizVar != Cevap::Hayir) {  // durmuştu, geri geldi
      y.ekle("*");
      yildizVar = true;
    }
    if (b.yas != Yas::Yetiskin) y.ekle(" %s", yasAdi(b.yas));
    if (alerjiVar(k.bilgi)) y.ekle(" · ALERJİ VAR");  // hangisi, kazazedenin QR'ında
    if (b.nabizVar != Cevap::Hayir && b.nabizHizi < 0 && b.spo2 < 0) {
      y.ekle("\nDeğerler ölçülemedi\n");
    } else {
      y.ekle("\nNabız %s, oksijen %s\n", nabiz, spo2);
    }
  }
  if (yildizVar) y.ekle("\n* nabzı durmuştu\n");
  return y.sonuc();
}

namespace {

// Kazazedenin söyledikleri. enFazlaSoru: baştan kaç soru yazılsın.
void bilgileriYaz(Yazici& y, const Bilgi& b, uint32_t simdiMs, int enFazlaSoru) {
  if (b.konusma == Konusma::Sorulmadi) return;
  if (b.konusma == Konusma::Hayir) y.ekle("\nKazazede konuşamıyor\n");
  if (!cevapVar(b)) return;
  int dk = farkMs(simdiMs, b.zamanMs) / kDakikaMs;
  if (dk < 0) dk = 0;
  y.ekle(b.konusma == Konusma::Hayir ? "ÖNCEDEN SÖYLEDİĞİ" : "\nKAZAZEDENİN SÖYLEDİĞİ");
  y.ekle(" (%d dk önce%s)\n", dk, b.bitti ? "" : ", yarım kaldı");
  char s[256];
  for (int i = 0; i < enFazlaSoru; ++i) {
    if (b.cevap[i].durum == SoruDurumu::Sorulmadi) continue;
    if (i == static_cast<int>(Soru::Alerji) && alerjiVar(b)) {
      y.ekle("Alerji: yukarıda yazıyor\n");
      continue;
    }
    cevapYazisi(b, i, s, sizeof s);
    y.ekle("%s: %s\n", soruTanimi(i).ad, s);
  }
}

// kisalik: 0 her şey; 1 ilk üç soru; 2 değişim de yok.
int kazazedeYaz(const Kazazede& k, int kitNo, int bileklik, uint32_t simdiMs, char* yazi,
                int boyut, int kisalik) {
  char kod[12];
  if (kazazedeKodu(kitNo, bileklik, kod, sizeof kod) < 0) return -1;
  const Bulgular b = anlikBulgular(k, simdiMs);
  const DegerDurumlari durum = degerDurumlari(b);
  const Karar karar = kazazedeKarari(k, simdiMs);
  Yazici y(yazi, boyut);

  y.ekle("TRİYAJ-360 · %s\n", kod);
  y.ekle("%s %s", renkDairesi(karar.renk), renkAdi(karar.renk));
  switch (karar.renk) {
    case Renk::Kirmizi:
      if (b.nabizVar == Cevap::Hayir) y.ekle(" · nabız yok");
      else y.ekle(" · kritik: %s", adimAdi(karar.adim));
      break;
    case Renk::Sari:
      if (durum.nabiz == Durum::Anormal || durum.oksijen == Durum::Anormal) {
        y.ekle(" · normal dışı: %s", adimAdi(karar.adim));
      } else {
        y.ekle(" · %s ölçülemedi", adimAdi(karar.adim));
      }
      break;
    case Renk::Yesil: break;
    case Renk::Mor: y.ekle(" · yaşam belirtisi alınamadı"); break;
    default: y.ekle(" · değer eksik"); break;
  }
  y.ekle("\n");
  if (alerjiVar(k.bilgi)) {  // en önemlisi: renkten hemen sonra
    char alerji[256];
    cevapYazisi(k.bilgi, static_cast<int>(Soru::Alerji), alerji, sizeof alerji);
    y.ekle("⚠ ALERJİ: %s\n", alerji);
  }
  y.ekle("\n");

  y.ekle("SON DEĞERLER (QR oluştuğu an)\n");
  nabizSatiri(y, k, b, simdiMs);
  oksijenSatiri(y, k, b, simdiMs);
  if (k.nabizDurduGoruldu && b.nabizVar == Cevap::Evet) y.ekle("Nabzı bir kez durmuştu\n");
  y.ekle("\n");
  if (k.turSecildi) {
    y.ekle("Yaş grubu: %s\n", yasAdi(b.yas));
  } else {
    y.ekle("Yaş grubu: seçilmedi\n");
  }
  if (k.oyku != 0) {
    y.ekle("Olay:");
    bool ilk = true;
    for (int i = 0; i < kOykuSayisi; ++i) {
      if (!oykuVar(k, static_cast<Oyku>(i))) continue;
      if (!ilk) y.ekle(",");
      y.ekle(" %s", kOykuAdi[i]);
      ilk = false;
    }
    y.ekle("\n");
  }
  if (k.olculdu) {
    int32_t gecen = farkMs(simdiMs, k.sonBakisMs);
    if (gecen < 0) gecen = 0;
    y.ekle("Personel en son %d dk önce baktı\n", static_cast<int>(gecen / kDakikaMs));
  } else {
    y.ekle("Personelin ilk bakışı bitmedi\n");
  }

  bilgileriYaz(y, k.bilgi, simdiMs, kisalik == 0 ? kSoruSayisi : 3);
  if (k.bilgi.konusma != Konusma::Sorulmadi) y.ekle("\n");

  const Gecmis& g = k.gecmis;
  if (g.adet() == 0) {
    y.ekle("Takip süresi: 1 dakikadan az\n");
  } else if (g.adet() == Gecmis::kKapasite) {
    y.ekle("Takip süresi: en az %d dakika\n", g.adet());  // daha eskisi silinmiş olabilir
  } else {
    y.ekle("Takip süresi: %d dakika\n", g.adet());
  }
  if (g.adet() > 0) {
    if (kisalik < 2) degisimYaz(y, g, simdiMs);
    renkDegisimiYaz(y, g, simdiMs);
  }
  return y.sonuc();
}

}  // namespace

int kazazedeMetni(const Kazazede& k, int kitNo, int bileklik, uint32_t simdiMs, char* yazi,
                  int boyut, int enFazla) {
  // En uzunu sığmazsa bir kısası denenir. Bilgi yoksa kısaltılacak bir şey de yok.
  int n = kazazedeYaz(k, kitNo, bileklik, simdiMs, yazi, boyut, 0);
  if (!cevapVar(k.bilgi)) return n;
  for (int kisalik = 1; kisalik <= 2 && (n < 0 || n > enFazla); ++kisalik) {
    n = kazazedeYaz(k, kitNo, bileklik, simdiMs, yazi, boyut, kisalik);
  }
  return n;
}
