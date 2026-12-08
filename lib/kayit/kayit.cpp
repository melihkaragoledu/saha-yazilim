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

// Bir dakikanın baytları bozuk değil mi: evet/hayır 0 ya da 1, renk 0-3.
bool dakikaGecerli(const uint8_t p[kDakikaBayt]) {
  return p[6] <= 1 && p[7] <= 1 && p[8] <= static_cast<int>(Renk::Belirsiz);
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
    default: return "BELİRSİZ";
  }
}

char renkHarfi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return 'K';
    case Renk::Sari: return 'S';
    case Renk::Yesil: return 'Y';
    default: return '?';
  }
}

const char* adimAdi(Adim a) {
  switch (a) {
    case Adim::Solunum: return "nefes";
    case Adim::SolunumHizi: return "nefes hızı";
    case Adim::Dolasim: return "nabız";
    case Adim::Bilinc: return "bilinç";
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

const char* kCubuk[8] = {"▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"};

// Olay özetinde kısa bilinç: yetişkinde komutaya uyar/uymaz, çocukta ve bebekte AVPU.
const char* kisaBilinc(const Bulgular& b) {
  if (b.yas == Yas::Yetiskin) {
    if (b.komutaUyuyor == Cevap::Evet) return "uyar";
    if (b.komutaUyuyor == Cevap::Hayir) return "uymaz";
    return "?";
  }
  switch (b.avpu) {
    case Avpu::Uyanik: return "A";
    case Avpu::Sese: return "V";
    case Avpu::AgriyaUygun: return "P";
    case Avpu::AgriyaUygunsuz: return "P-";
    case Avpu::Tepkisiz: return "U";
    default: return "?";
  }
}

const char* uzunBilinc(const Bulgular& b) {
  if (b.yas == Yas::Yetiskin) {
    if (b.komutaUyuyor == Cevap::Evet) return "komutaya uyuyor";
    if (b.komutaUyuyor == Cevap::Hayir) return "komutaya uymuyor";
    return "sorulmadı";
  }
  switch (b.avpu) {
    case Avpu::Uyanik: return "A, uyanık";
    case Avpu::Sese: return "V, sese tepki veriyor";
    case Avpu::AgriyaUygun: return "P, ağrıya uygun tepki";
    case Avpu::AgriyaUygunsuz: return "P, ağrıya uygunsuz tepki";
    case Avpu::Tepkisiz: return "U, tepkisiz";
    default: return "sorulmadı";
  }
}

// "yok", "18" (birimle: "18/dk") ya da "?".
void hizYaz(char* s, int boyut, Cevap var, int hiz, bool birim) {
  if (var == Cevap::Hayir) {
    std::snprintf(s, static_cast<size_t>(boyut), "yok");
  } else if (hiz >= 0 && birim) {
    std::snprintf(s, static_cast<size_t>(boyut), "%d/dk", hiz);
  } else if (hiz >= 0) {
    std::snprintf(s, static_cast<size_t>(boyut), "%d", hiz);
  } else {
    std::snprintf(s, static_cast<size_t>(boyut), "?");
  }
}

// Oksijen: "97" ya da "?"; yüzde işaretini çağıran yazar.
void spo2Yaz(char* s, int boyut, int spo2) {
  if (spo2 >= 0) {
    std::snprintf(s, static_cast<size_t>(boyut), "%d", spo2);
  } else {
    std::snprintf(s, static_cast<size_t>(boyut), "?");
  }
}

// ATT'nin sırasında a (a. bileklik), b'den önce mi gelir? Önce renk (kırmızı, belirsiz,
// sarı, yeşil), sonra kritik değer uyarısı olan, sonra bileklik numarası.
bool attOnce(const Karar& a, int ia, const Karar& b, int ib) {
  if (a.renk != b.renk) return renkSirasi(a.renk) < renkSirasi(b.renk);
  const bool ka = a.kritikUyari != Adim::Hicbiri;
  const bool kb = b.kritikUyari != Adim::Hicbiri;
  if (ka != kb) return ka;
  return ia < ib;
}

// Sensör sorunu varsa adı; yoksa nullptr.
const char* sorunAdi(SensorDurumu d) {
  switch (d) {
    case SensorDurumu::BagliDegil: return "takılmadı";
    case SensorDurumu::TemasYok: return "çıktı";
    case SensorDurumu::Kayip: return "kayıp";
    default: return nullptr;
  }
}

// Bir değerin son dakikalarını yazıyla çizer: her dakika bir çubuk, en küçük değer ▁,
// en büyük █. Ölçüm olmayan dakika (-1) "·". Sonda en küçük ve en büyük değer.
void grafik(Yazici& y, const char* ad, const int degerler[], int adet) {
  int enKucuk = -1;
  int enBuyuk = -1;
  for (int i = 0; i < adet; ++i) {
    const int v = degerler[i];
    if (v < 0) continue;
    if (enKucuk < 0 || v < enKucuk) enKucuk = v;
    if (v > enBuyuk) enBuyuk = v;
  }
  if (enBuyuk < 0) {
    y.ekle("%s: ölçüm yok\n", ad);
    return;
  }
  y.ekle("%s ", ad);
  for (int i = 0; i < adet; ++i) {
    const int v = degerler[i];
    if (v < 0) {
      y.ekle("·");
    } else if (enBuyuk == enKucuk) {
      y.ekle("%s", kCubuk[3]);
    } else {
      y.ekle("%s", kCubuk[(v - enKucuk) * 7 / (enBuyuk - enKucuk)]);
    }
  }
  if (enBuyuk == enKucuk) {
    y.ekle(" %d\n", enBuyuk);
  } else {
    y.ekle(" %d-%d\n", enKucuk, enBuyuk);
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
  p[0] = bayt(d.nefes);
  p[1] = bayt(d.nabiz);
  p[2] = bayt(d.spo2);
  p[3] = bayt(d.gozOlcum);
  p[4] = bayt(d.gozHareket);
  if (d.sicaklik < 0) {
    p[5] = 255;  // yok
  } else {
    p[5] = bayt((d.sicaklik + 1) / 2);  // yarısı, yuvarlanarak
  }
  p[6] = evetHayir(d.nefesYok);
  p[7] = evetHayir(d.nabizYok);
  p[8] = static_cast<uint8_t>(d.renk);
}

DakikaKaydi dakikaCoz(const uint8_t p[kDakikaBayt], uint32_t bitisMs) {
  DakikaKaydi d;
  d.bitisMs = bitisMs;
  d.nefes = deger(p[0]);
  d.nabiz = deger(p[1]);
  d.spo2 = deger(p[2]);
  d.gozOlcum = deger(p[3]);
  d.gozHareket = deger(p[4]);
  if (p[5] == 255) {
    d.sicaklik = -1;  // yok
  } else {
    d.sicaklik = p[5] * 2;
  }
  d.nefesYok = p[6] == 1;
  d.nabizYok = p[7] == 1;
  d.renk = static_cast<Renk>(p[8]);
  return d;
}

int kazazedePaketle(const Kazazede& k, uint8_t* veri, int boyut) {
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
  veri[3] = evetHayir(k.nefesYokGoruldu);
  veri[4] = evetHayir(k.maskeYok);
  veri[5] = static_cast<uint8_t>(b.yas);
  veri[6] = static_cast<uint8_t>(b.komutaUyuyor);
  veri[7] = static_cast<uint8_t>(b.avpu);
  veri[8] = k.oyku;
  veri[9] = static_cast<uint8_t>(k.ziyaretRengi);
  veri[10] = static_cast<uint8_t>(k.ziyaretUyarisi);
  yaz32(veri + 11, k.sonZiyaretMs);
  veri[15] = parca;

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
  for (int i = 1; i <= 4; ++i) {
    if (veri[i] > 1) return false;  // evet/hayır
  }
  if (veri[5] > static_cast<int>(Yas::Bebek) || veri[6] > static_cast<int>(Cevap::Hayir) ||
      veri[7] > static_cast<int>(Avpu::Tepkisiz) || veri[8] > kOykuEnFazla ||
      veri[9] > static_cast<int>(Renk::Belirsiz) || veri[10] > static_cast<int>(Adim::Hicbiri)) {
    return false;
  }

  // Önce parçalar denetlenir: veri bozuksa k'ye dokunulmaz.
  const int parca = veri[15];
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
  k.nefesYokGoruldu = veri[3] == 1;
  k.maskeYok = veri[4] == 1;
  k.bulgular.yas = static_cast<Yas>(veri[5]);
  k.bulgular.komutaUyuyor = static_cast<Cevap>(veri[6]);
  k.bulgular.avpu = static_cast<Avpu>(veri[7]);
  k.oyku = veri[8];
  k.ziyaretRengi = static_cast<Renk>(veri[9]);
  k.ziyaretUyarisi = static_cast<Adim>(veri[10]);
  k.sonZiyaretMs = oku32(veri + 11) + kaydirMs;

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

bool kitKaydet(const Kazazede kit[], int adet, int kitNo, uint32_t simdiMs, const char* dosya) {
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
    const int n = kazazedePaketle(kit[i], veri, kKayitEnFazlaBayt);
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
  // Yeni dosya tamam: eskinin yerine konur. Arada elektrik kesilirse okuma ".yeni"yi bulur.
  std::remove(dosya);
  return std::rename(yeni, dosya) == 0;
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

// --- QR metinleri ---

int olayOzeti(const Kazazede kazazedeler[], int adet, int kitNo, uint32_t simdiMs, char* yazi,
              int boyut) {
  if (adet < 0 || adet > kOzetEnFazla || kitNo < 1 || kitNo > 999) return -1;

  // Kullanılan bileklikler ATT sırasıyla: her yeni bileklik, kendinden sonra gelenler bir
  // sağa kaydırılarak yerine konur.
  int sira[kOzetEnFazla];
  Karar karar[kOzetEnFazla];
  int n = 0;
  int kirmizi = 0, sari = 0, yesil = 0, belirsiz = 0;
  for (int i = 0; i < adet; ++i) {
    if (!kullanimda(kazazedeler[i], simdiMs)) continue;
    karar[i] = kazazedeKarari(kazazedeler[i], simdiMs);
    switch (karar[i].renk) {
      case Renk::Kirmizi: ++kirmizi; break;
      case Renk::Sari: ++sari; break;
      case Renk::Yesil: ++yesil; break;
      default: ++belirsiz; break;
    }
    int j = n;
    while (j > 0 && attOnce(karar[i], i, karar[sira[j - 1]], sira[j - 1])) {
      sira[j] = sira[j - 1];
      --j;
    }
    sira[j] = i;
    ++n;
  }

  Yazici y(yazi, boyut);
  y.ekle("TRİYAJ · KİT %03d · ATT sırası\n", kitNo);
  if (n == 0) {
    y.ekle("Kazazede yok\n");
    return y.sonuc();
  }
  y.ekle("%d kazazede: %d kırmızı, %d sarı, %d yeşil", n, kirmizi, sari, yesil);
  if (belirsiz > 0) y.ekle(", %d belirsiz", belirsiz);
  y.ekle("\n");

  for (int s = 0; s < n; ++s) {
    const int i = sira[s];
    const Kazazede& k = kazazedeler[i];
    const Bulgular& b = k.bulgular;
    char nefes[8], nabiz[8], spo2[8];
    hizYaz(nefes, sizeof nefes, b.nefesAliyor, b.solunumHizi, false);
    hizYaz(nabiz, sizeof nabiz, b.nabizVar, b.nabizHizi, false);
    spo2Yaz(spo2, sizeof spo2, k.bileklik.spo2(simdiMs));
    y.ekle("H%02d", i + 1);
    if (b.yas != Yas::Yetiskin) y.ekle(" %s", yasAdi(b.yas));
    y.ekle(" %s", renkAdi(karar[i].renk));
    if (karar[i].kritikUyari != Adim::Hicbiri) y.ekle("!");
    if (k.nefesYokGoruldu) y.ekle("*");
    y.ekle(" N %s Nb %s %%%s B %s\n", nefes, nabiz, spo2, kisaBilinc(b));
  }
  y.ekle("N nefes/dk, Nb nabız/dk, %% SpO2, B bilinç (komutaya uyar/uymaz; çocuk, bebek: AVPU)\n");
  y.ekle("! kritik değer, * nefesi durmuştu, ? bilinmiyor\n");
  return y.sonuc();
}

int kazazedeMetni(const Kazazede& k, int kitNo, int bileklik, uint32_t simdiMs, char* yazi,
                  int boyut) {
  char kod[12];
  if (kazazedeKodu(kitNo, bileklik, kod, sizeof kod) < 0) return -1;
  const Bulgular& b = k.bulgular;
  const Karar karar = kazazedeKarari(k, simdiMs);
  Yazici y(yazi, boyut);

  if (k.turSecildi) {
    y.ekle("TRİYAJ · %s · %s\n", kod, yasAdi(b.yas));
  } else {
    y.ekle("TRİYAJ · %s · yaş grubu seçilmedi\n", kod);
  }
  switch (karar.renk) {
    case Renk::Kirmizi:
      if (karar.adim != Adim::Solunum) {
        y.ekle("KIRMIZI · üç değer kritik\n");
      } else if (b.nefesAliyor == Cevap::Hayir) {
        y.ekle("KIRMIZI · nefes yok\n");
      } else {
        y.ekle("KIRMIZI · nefesi durmuştu\n");
      }
      break;
    case Renk::Sari: y.ekle("SARI · normal dışı: %s\n", adimAdi(karar.adim)); break;
    case Renk::Yesil: y.ekle("YEŞİL\n"); break;
    default: y.ekle("BELİRSİZ · eksik: %s\n", adimAdi(karar.adim)); break;
  }
  if (karar.kritikUyari != Adim::Hicbiri) y.ekle("! Kritik değer: %s\n", adimAdi(karar.kritikUyari));

  char nefes[12], nabiz[12], spo2[8];
  hizYaz(nefes, sizeof nefes, b.nefesAliyor, b.solunumHizi, true);
  hizYaz(nabiz, sizeof nabiz, b.nabizVar, b.nabizHizi, true);
  spo2Yaz(spo2, sizeof spo2, k.bileklik.spo2(simdiMs));
  y.ekle("Nefes %s · Nabız %s · SpO2 %%%s\n", nefes, nabiz, spo2);
  y.ekle("Bilinç: %s\n", uzunBilinc(b));
  if (k.olculdu) {
    int32_t gecen = farkMs(simdiMs, k.sonZiyaretMs);
    if (gecen < 0) gecen = 0;
    y.ekle("Son ziyaret %d dk önce\n", static_cast<int>(gecen / kDakikaMs));
  } else {
    y.ekle("İlk ziyaret bitmedi\n");
  }

  const Gecmis& g = k.gecmis;
  if (k.maskeYok) {
    y.ekle("Göz: maske yok\n");
  } else {
    int olcum = 0;
    int hareket = 0;
    int bas = 0;  // son kGozDakika dakika
    if (g.adet() > kGozDakika) bas = g.adet() - kGozDakika;
    for (int i = bas; i < g.adet(); ++i) {
      olcum += g.kayit(i).gozOlcum;
      hareket += g.kayit(i).gozHareket;
    }
    if (olcum > 0) {
      y.ekle("Göz (son %d dk): %d ölçüm, hareket görülen %d\n", kGozDakika, olcum, hareket);
    } else {
      y.ekle("Göz: ölçüm yok\n");
    }
  }
  const int sicaklik = k.maske.sicaklik(simdiMs);
  if (sicaklik >= 0) y.ekle("Maske sıcaklığı %d,%d °C (deri)\n", sicaklik / 10, sicaklik % 10);

  if (k.oyku != 0) {
    y.ekle("Öykü:");
    bool ilk = true;
    for (int i = 0; i < kOykuSayisi; ++i) {
      if (!oykuVar(k, static_cast<Oyku>(i))) continue;
      if (!ilk) y.ekle(",");
      y.ekle(" %s", kOykuAdi[i]);
      ilk = false;
    }
    y.ekle("\n");
  }

  // Yerinde olmayan sensörler: değerleri eski olabilir.
  const char* bileklikSorunu = sorunAdi(k.bileklik.durum(simdiMs));
  const char* solunumSorunu = sorunAdi(k.solunum.durum(simdiMs));
  const SensorDurumu maskeDurumu = k.maske.durum(simdiMs);
  const char* maskeSorunu = nullptr;  // takılmamış maske sorun sayılmaz
  if (maskeDurumu != SensorDurumu::BagliDegil) maskeSorunu = sorunAdi(maskeDurumu);
  if (bileklikSorunu || solunumSorunu || maskeSorunu) {
    y.ekle("Sensör:");
    bool ilk = true;
    if (bileklikSorunu) {
      y.ekle(" bileklik %s", bileklikSorunu);
      ilk = false;
    }
    if (solunumSorunu) {
      if (!ilk) y.ekle(",");
      y.ekle(" solunum %s", solunumSorunu);
      ilk = false;
    }
    if (maskeSorunu) {
      if (!ilk) y.ekle(",");
      y.ekle(" maske %s", maskeSorunu);
    }
    y.ekle("\n");
  }

  if (g.adet() > 0) {
    int bas = 0;  // son kGrafikDakika dakika
    if (g.adet() > kGrafikDakika) bas = g.adet() - kGrafikDakika;
    const int n = g.adet() - bas;  // en çok kGrafikDakika
    int nefes[kGrafikDakika], nabiz[kGrafikDakika], spo2[kGrafikDakika];
    for (int i = 0; i < n; ++i) {
      const DakikaKaydi& d = g.kayit(bas + i);
      nefes[i] = d.nefes;
      nabiz[i] = d.nabiz;
      spo2[i] = d.spo2;
    }
    y.ekle("Son %d dk, soldan sağa (· ölçüm yok):\n", n);
    grafik(y, "Nefes", nefes, n);
    grafik(y, "Nabız", nabiz, n);
    grafik(y, "SpO2", spo2, n);
    y.ekle("Renk ");
    for (int i = bas; i < g.adet(); ++i) y.ekle("%c", renkHarfi(g.kayit(i).renk));
    y.ekle(" (K kırmızı, S sarı, Y yeşil, ? belirsiz)\n");
  }
  y.ekle("Kayıt: %d dk\n", g.adet());
  return y.sonuc();
}
