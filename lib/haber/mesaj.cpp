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

int mesajBoyu(MesajTuru tur) {
  switch (tur) {
    case MesajTuru::Bileklik: return kMesajBaslikBayt + 6;
    case MesajTuru::Parmak: return kMesajBaslikBayt + 6;
    case MesajTuru::Durum: return kMesajBaslikBayt + 7;
    default: return kMesajBaslikBayt;  // Dugme, YanipSon, Bul: yalnız başlık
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

// Parmak, Bileklik mesajının aynısı; yalnız türü farklı.
int parmakMesaji(int kitNo, int kazazede, const BileklikOkuma& o, uint8_t m[]) {
  bileklikMesaji(kitNo, kazazede, o, m);
  m[0] = static_cast<uint8_t>(MesajTuru::Parmak);
  return mesajBoyu(MesajTuru::Parmak);
}

int dugmeMesaji(int kitNo, int kazazede, uint8_t m[]) {
  baslikYaz(MesajTuru::Dugme, kitNo, kazazede, m);
  return mesajBoyu(MesajTuru::Dugme);
}

int yanipSonMesaji(int kitNo, int kazazede, uint8_t m[]) {
  baslikYaz(MesajTuru::YanipSon, kitNo, kazazede, m);
  return mesajBoyu(MesajTuru::YanipSon);
}

int bulMesaji(int kitNo, int kazazede, uint8_t m[]) {
  baslikYaz(MesajTuru::Bul, kitNo, kazazede, m);
  return mesajBoyu(MesajTuru::Bul);
}

int durumMesaji(int kitNo, int kazazede, const Degerler& d, uint8_t m[]) {
  baslikYaz(MesajTuru::Durum, kitNo, kazazede, m);
  m[4] = static_cast<uint8_t>(d.renk);
  ikiBaytYaz(m, 5, d.nabiz);
  m[7] = bayt(d.spo2);
  m[8] = static_cast<uint8_t>(d.nabizVar);
  m[9] = static_cast<uint8_t>(d.bileklik);
  m[10] = static_cast<uint8_t>(d.parmak);
  return mesajBoyu(MesajTuru::Durum);
}

// --- Mesaj okuma ---

bool baslikOku(const uint8_t m[], int uzunluk, MesajTuru& tur, int& kitNo, int& kazazede) {
  if (uzunluk < kMesajBaslikBayt) return false;
  if (m[0] < static_cast<int>(MesajTuru::Bileklik)) return false;
  if (m[0] > static_cast<int>(MesajTuru::Bul)) return false;
  const MesajTuru t = static_cast<MesajTuru>(m[0]);
  if (uzunluk != mesajBoyu(t)) return false;
  tur = t;
  kitNo = ikiBaytOku(m, 1);
  kazazede = deger(m[3]);
  return true;
}

bool cihazOku(const uint8_t m[], uint32_t zamanMs, BileklikOkuma& o) {
  if (m[4] > 1 || m[5] > 1) return false;
  o.zamanMs = zamanMs;
  o.temas = m[4] == 1;
  o.kipirdama = m[5] == 1;
  o.kalite = deger(m[6]);
  o.nabiz = ikiBaytOku(m, 7);
  o.spo2 = deger(m[9]);
  return true;
}

bool durumOku(const uint8_t m[], Degerler& d) {
  if (m[4] > static_cast<int>(Renk::Belirsiz)) return false;
  if (m[8] > static_cast<int>(Cevap::Hayir)) return false;
  if (m[9] > static_cast<int>(SensorDurumu::Kayip)) return false;
  if (m[10] > static_cast<int>(SensorDurumu::Kayip)) return false;
  d.renk = static_cast<Renk>(m[4]);
  d.nabiz = ikiBaytOku(m, 5);
  d.spo2 = deger(m[7]);
  d.nabizVar = static_cast<Cevap>(m[8]);
  d.bileklik = static_cast<SensorDurumu>(m[9]);
  d.parmak = static_cast<SensorDurumu>(m[10]);
  return true;
}
