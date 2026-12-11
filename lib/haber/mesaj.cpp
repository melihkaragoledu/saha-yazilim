// Haberleşme mesajları. Biçim mesaj.h dosyasının başında.

#include "mesaj.h"

namespace {

// --- Bayt biçimi (kayit.cpp'deki gibi) ---

// Sayı: -1 (yok) 255 olur; büyük değer 254'te kesilir.
uint8_t bayt(int v) {
  if (v < 0) return 255;
  if (v > 254) return 254;
  return static_cast<uint8_t>(v);
}

int deger(uint8_t b) {
  if (b == 255) return -1;
  return b;
}

uint8_t evetHayir(bool b) {
  if (b) return 1;
  return 0;
}

// İki baytlık sayı, küçük bayt önce: -1 (yok) 65535 olur; büyük değer 65534'te kesilir.
void ikiBaytYaz(uint8_t m[], int yer, int v) {
  int s = v;
  if (s > 65534) s = 65534;
  if (s < 0) s = 65535;
  m[yer] = static_cast<uint8_t>(s % 256);
  m[yer + 1] = static_cast<uint8_t>(s / 256);
}

int ikiBaytOku(const uint8_t m[], int yer) {
  const int s = m[yer] + m[yer + 1] * 256;
  if (s == 65535) return -1;
  return s;
}

void baslikYaz(MesajTuru tur, int kitNo, int kazazede, uint8_t m[]) {
  m[0] = static_cast<uint8_t>(tur);
  ikiBaytYaz(m, 1, kitNo);
  m[3] = bayt(kazazede);
}

// Türün mesaj uzunluğu. QrParca'nın uzunluğu yazıya göre değişir: -1.
int mesajBoyu(MesajTuru tur) {
  switch (tur) {
    case MesajTuru::Bileklik: return kMesajBaslikBayt + 6;
    case MesajTuru::Solunum: return kMesajBaslikBayt + 2;
    case MesajTuru::Maske: return kMesajBaslikBayt + 4;
    case MesajTuru::Giris: return kMesajBaslikBayt + 3;
    case MesajTuru::Oyku: return kMesajBaslikBayt + 2;
    case MesajTuru::Bakilmamis: return kMesajBaslikBayt + 1;
    case MesajTuru::Ekran: return kMesajBaslikBayt + 12;
    case MesajTuru::QrParca: return -1;
    case MesajTuru::Degerler: return kMesajBaslikBayt + 8;
    case MesajTuru::Goz: return kMesajBaslikBayt + 1;
    case MesajTuru::Durum: return kMesajBaslikBayt + 9;
    default: return kMesajBaslikBayt;  // Dugme, QrIste, YanipSon, TestIste: yalnız başlık
  }
}

}  // namespace

// --- Mesaj yazma ---

int bileklikMesaji(int kitNo, int kazazede, const BileklikOkuma& o, uint8_t m[]) {
  baslikYaz(MesajTuru::Bileklik, kitNo, kazazede, m);
  m[4] = evetHayir(o.temas);
  m[5] = evetHayir(o.kipirdama);
  m[6] = bayt(o.kalite);
  ikiBaytYaz(m, 7, o.nabiz);
  m[9] = bayt(o.spo2);
  return mesajBoyu(MesajTuru::Bileklik);
}

int solunumMesaji(int kitNo, int kazazede, const KanulOkuma& o, uint8_t m[]) {
  baslikYaz(MesajTuru::Solunum, kitNo, kazazede, m);
  m[4] = evetHayir(o.takili);
  m[5] = evetHayir(o.nefes);
  return mesajBoyu(MesajTuru::Solunum);
}

int maskeMesaji(int kitNo, int kazazede, const MaskeOkuma& o, uint8_t m[]) {
  baslikYaz(MesajTuru::Maske, kitNo, kazazede, m);
  m[4] = evetHayir(o.takili);
  m[5] = bayt(o.goz);
  ikiBaytYaz(m, 6, o.sicaklik);
  return mesajBoyu(MesajTuru::Maske);
}

int dugmeMesaji(int kitNo, int kazazede, uint8_t m[]) {
  baslikYaz(MesajTuru::Dugme, kitNo, kazazede, m);
  return mesajBoyu(MesajTuru::Dugme);
}

int girisMesaji(int kitNo, int kazazede, Ekran ekran, Giris g, Yas yas, uint8_t m[]) {
  baslikYaz(MesajTuru::Giris, kitNo, kazazede, m);
  m[4] = static_cast<uint8_t>(ekran);
  m[5] = static_cast<uint8_t>(g);
  m[6] = static_cast<uint8_t>(yas);
  return mesajBoyu(MesajTuru::Giris);
}

int oykuMesaji(int kitNo, int kazazede, Oyku o, bool var, uint8_t m[]) {
  baslikYaz(MesajTuru::Oyku, kitNo, kazazede, m);
  m[4] = static_cast<uint8_t>(o);
  m[5] = evetHayir(var);
  return mesajBoyu(MesajTuru::Oyku);
}

int bakilmamisMesaji(int kitNo, bool var, uint8_t m[]) {
  baslikYaz(MesajTuru::Bakilmamis, kitNo, -1, m);
  m[4] = evetHayir(var);
  return mesajBoyu(MesajTuru::Bakilmamis);
}

int qrIsteMesaji(int kitNo, int kazazede, uint8_t m[]) {
  baslikYaz(MesajTuru::QrIste, kitNo, kazazede, m);
  return mesajBoyu(MesajTuru::QrIste);
}

int ekranMesaji(int kitNo, const EkranBilgisi& e, uint8_t m[]) {
  baslikYaz(MesajTuru::Ekran, kitNo, -1, m);
  m[4] = evetHayir(e.siraVar);
  m[5] = bayt(e.siraKazazede);
  m[6] = static_cast<uint8_t>(e.sebep);
  m[7] = static_cast<uint8_t>(e.siraRenk);
  m[8] = bayt(e.ziyaretKazazede);
  m[9] = static_cast<uint8_t>(e.ekran);
  m[10] = static_cast<uint8_t>(e.karar.renk);
  m[11] = static_cast<uint8_t>(e.karar.adim);
  ikiBaytYaz(m, 12, e.kalanSn);
  ikiBaytYaz(m, 14, e.kullanilan);
  return mesajBoyu(MesajTuru::Ekran);
}

int yanipSonMesaji(int kitNo, int kazazede, uint8_t m[]) {
  baslikYaz(MesajTuru::YanipSon, kitNo, kazazede, m);
  return mesajBoyu(MesajTuru::YanipSon);
}

int testIsteMesaji(int kitNo, int kazazede, uint8_t m[]) {
  baslikYaz(MesajTuru::TestIste, kitNo, kazazede, m);
  return mesajBoyu(MesajTuru::TestIste);
}

int degerMesaji(int kitNo, int kazazede, const Degerler& d, uint8_t m[]) {
  baslikYaz(MesajTuru::Degerler, kitNo, kazazede, m);
  m[4] = static_cast<uint8_t>(d.renk);
  ikiBaytYaz(m, 5, d.nabiz);
  m[7] = bayt(d.spo2);
  m[8] = bayt(d.nefesHizi);
  m[9] = static_cast<uint8_t>(d.nefesAliyor);
  m[10] = static_cast<uint8_t>(d.bileklik);
  m[11] = static_cast<uint8_t>(d.solunum);
  return mesajBoyu(MesajTuru::Degerler);
}

// Durum, Degerler'in aynısı; sonunda bir bayt: ziyaret sürüyor mu.
int durumMesaji(int kitNo, int kazazede, const Degerler& d, bool ziyarette, uint8_t m[]) {
  degerMesaji(kitNo, kazazede, d, m);
  m[0] = static_cast<uint8_t>(MesajTuru::Durum);
  m[12] = evetHayir(ziyarette);
  return mesajBoyu(MesajTuru::Durum);
}

int gozMesaji(int kitNo, GozTepkisi g, uint8_t m[]) {
  baslikYaz(MesajTuru::Goz, kitNo, -1, m);
  m[4] = static_cast<uint8_t>(g);
  return mesajBoyu(MesajTuru::Goz);
}

int qrParcaSayisi(int uzunluk) {
  if (uzunluk <= 0) return 0;
  return (uzunluk + kQrParcaYazi - 1) / kQrParcaYazi;  // yukarı yuvarlanır: 201 bayt 2 parça
}

int qrParcaMesaji(int kitNo, int kazazede, int metinNo, const char yazi[], int uzunluk,
                  int parca, uint8_t m[]) {
  const int sayi = qrParcaSayisi(uzunluk);
  if (parca < 0 || parca >= sayi || sayi > kQrEnFazlaParca) return 0;
  const int bas = parca * kQrParcaYazi;  // parçanın metindeki yeri
  int boy = uzunluk - bas;
  if (boy > kQrParcaYazi) boy = kQrParcaYazi;

  baslikYaz(MesajTuru::QrParca, kitNo, kazazede, m);
  m[4] = static_cast<uint8_t>(metinNo % 256);
  m[5] = static_cast<uint8_t>(parca);
  m[6] = static_cast<uint8_t>(sayi);
  for (int i = 0; i < boy; ++i) {
    m[kQrParcaBaslikBayt + i] = static_cast<uint8_t>(yazi[bas + i]);
  }
  return kQrParcaBaslikBayt + boy;
}

// --- Mesaj okuma ---

bool baslikOku(const uint8_t m[], int uzunluk, MesajTuru& tur, int& kitNo, int& kazazede) {
  if (uzunluk < kMesajBaslikBayt) return false;
  if (m[0] < static_cast<int>(MesajTuru::Bileklik)) return false;
  if (m[0] > static_cast<int>(MesajTuru::Durum)) return false;
  const MesajTuru t = static_cast<MesajTuru>(m[0]);
  if (t == MesajTuru::QrParca) {
    // En az bir bayt yazı, en çok bir parça.
    if (uzunluk <= kQrParcaBaslikBayt) return false;
    if (uzunluk > kQrParcaBaslikBayt + kQrParcaYazi) return false;
  } else if (uzunluk != mesajBoyu(t)) {
    return false;
  }
  tur = t;
  kitNo = ikiBaytOku(m, 1);
  kazazede = deger(m[3]);
  return true;
}

bool bileklikOku(const uint8_t m[], uint32_t zamanMs, BileklikOkuma& o) {
  if (m[4] > 1 || m[5] > 1) return false;
  o.zamanMs = zamanMs;
  o.temas = m[4] == 1;
  o.kipirdama = m[5] == 1;
  o.kalite = deger(m[6]);
  o.nabiz = ikiBaytOku(m, 7);
  o.spo2 = deger(m[9]);
  return true;
}

bool solunumOku(const uint8_t m[], uint32_t zamanMs, KanulOkuma& o) {
  if (m[4] > 1 || m[5] > 1) return false;
  o.zamanMs = zamanMs;
  o.takili = m[4] == 1;
  o.nefes = m[5] == 1;
  return true;
}

bool maskeOku(const uint8_t m[], uint32_t zamanMs, MaskeOkuma& o) {
  if (m[4] > 1) return false;
  if (m[5] > 1 && m[5] != 255) return false;  // göz: 1, 0 ya da 255 (ölçüm bitmedi)
  o.zamanMs = zamanMs;
  o.takili = m[4] == 1;
  o.goz = deger(m[5]);
  o.sicaklik = ikiBaytOku(m, 6);
  return true;
}

bool girisOku(const uint8_t m[], Ekran& ekran, Giris& g, Yas& yas) {
  if (m[4] > static_cast<int>(Ekran::Bitti)) return false;
  if (m[5] > static_cast<int>(Giris::Atla)) return false;
  if (m[6] > static_cast<int>(Yas::Bebek)) return false;
  ekran = static_cast<Ekran>(m[4]);
  g = static_cast<Giris>(m[5]);
  yas = static_cast<Yas>(m[6]);
  return true;
}

bool oykuOku(const uint8_t m[], Oyku& o, bool& var) {
  if (m[4] >= kOykuSayisi || m[5] > 1) return false;
  o = static_cast<Oyku>(m[4]);
  var = m[5] == 1;
  return true;
}

bool bakilmamisOku(const uint8_t m[], bool& var) {
  if (m[4] > 1) return false;
  var = m[4] == 1;
  return true;
}

bool ekranOku(const uint8_t m[], EkranBilgisi& e) {
  if (m[4] > 1) return false;
  if (m[6] > static_cast<int>(Sebep::Goz)) return false;
  if (m[7] > static_cast<int>(Renk::Belirsiz)) return false;
  if (m[9] > static_cast<int>(Ekran::Bitti)) return false;
  if (m[10] > static_cast<int>(Renk::Belirsiz)) return false;
  if (m[11] > static_cast<int>(Adim::Hicbiri)) return false;
  e.siraVar = m[4] == 1;
  e.siraKazazede = deger(m[5]);
  e.sebep = static_cast<Sebep>(m[6]);
  e.siraRenk = static_cast<Renk>(m[7]);
  e.ziyaretKazazede = deger(m[8]);
  e.ekran = static_cast<Ekran>(m[9]);
  e.karar.renk = static_cast<Renk>(m[10]);
  e.karar.adim = static_cast<Adim>(m[11]);
  e.kalanSn = ikiBaytOku(m, 12);
  e.kullanilan = ikiBaytOku(m, 14);
  return true;
}

bool degerOku(const uint8_t m[], Degerler& d) {
  if (m[4] > static_cast<int>(Renk::Belirsiz)) return false;
  if (m[9] > static_cast<int>(Cevap::Hayir)) return false;
  if (m[10] > static_cast<int>(SensorDurumu::Kayip)) return false;
  if (m[11] > static_cast<int>(SensorDurumu::Kayip)) return false;
  d.renk = static_cast<Renk>(m[4]);
  d.nabiz = ikiBaytOku(m, 5);
  d.spo2 = deger(m[7]);
  d.nefesHizi = deger(m[8]);
  d.nefesAliyor = static_cast<Cevap>(m[9]);
  d.bileklik = static_cast<SensorDurumu>(m[10]);
  d.solunum = static_cast<SensorDurumu>(m[11]);
  return true;
}

bool durumOku(const uint8_t m[], Degerler& d, bool& ziyarette) {
  if (m[12] > 1) return false;
  if (!degerOku(m, d)) return false;
  ziyarette = m[12] == 1;
  return true;
}

bool gozOku(const uint8_t m[], GozTepkisi& g) {
  if (m[4] > static_cast<int>(GozTepkisi::Yok)) return false;
  g = static_cast<GozTepkisi>(m[4]);
  return true;
}

bool qrParcaEkle(QrToplayici& q, const uint8_t m[], int uzunluk, int kitNo) {
  MesajTuru tur = MesajTuru::QrParca;
  int kit = 0;
  int kazazede = -1;
  if (!baslikOku(m, uzunluk, tur, kit, kazazede)) return false;
  if (tur != MesajTuru::QrParca || kit != kitNo) return false;
  const int metinNo = m[4];
  const int parca = m[5];
  const int sayi = m[6];
  const int boy = uzunluk - kQrParcaBaslikBayt;
  if (sayi > kQrEnFazlaParca || parca >= sayi) return false;  // sayı 0 ise de reddedilir
  if (parca < sayi - 1 && boy != kQrParcaYazi) return false;  // sondan başka her parça dolu

  // Başka bir metnin parçası geldi: eski parçalar atılır.
  if (metinNo != q.metinNo || kazazede != q.kazazede || sayi != q.parcaSayisi) {
    q = QrToplayici{};
    q.metinNo = metinNo;
    q.kazazede = kazazede;
    q.parcaSayisi = sayi;
  }
  for (int i = 0; i < boy; ++i) {
    q.yazi[parca * kQrParcaYazi + i] = static_cast<char>(m[kQrParcaBaslikBayt + i]);
  }
  q.geldi[parca] = true;
  if (parca == sayi - 1) q.uzunluk = parca * kQrParcaYazi + boy;

  for (int i = 0; i < sayi; ++i) {
    if (!q.geldi[i]) return false;  // eksik parça var
  }
  return true;
}
