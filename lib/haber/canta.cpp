// Merkezin hesap kısmı. Kurallar canta.h dosyasının başında.

#include "canta.h"

Canta::Canta(int kitNo) : kitNo_(kitNo) {}

bool Canta::mesajAl(const uint8_t m[], int uzunluk, uint32_t simdiMs) {
  MesajTuru tur = MesajTuru::Dugme;
  int kit = 0;
  int kazazede = -1;
  if (!baslikOku(m, uzunluk, tur, kit, kazazede)) return false;  // bozuk mesaj
  if (kit != kitNo_) return false;                               // başka kitin mesajı
  if (kazazede < 0 || kazazede >= kKitBoyu) return false;        // kitte olmayan kazazede

  if (tur == MesajTuru::Dugme) {
    dugme_ = kazazede;
    if (aranan_ == kazazede) aranan_ = -1;  // bulundu
    return true;
  }
  if (tur != MesajTuru::Bileklik && tur != MesajTuru::Parmak) return false;  // merkeze gelmez
  BileklikOkuma o;  // okumanın zamanı mesajın geldiği an
  if (!cihazOku(m, simdiMs, o)) return false;
  Kazazede& k = kit_[kazazede];
  if (tur == MesajTuru::Bileklik) k.bileklik.ekle(o);
  else k.parmak.ekle(o);
  return true;
}

void Canta::saniye(uint32_t simdiMs) {
  for (int i = 0; i < kKitBoyu; ++i) kazazedeGuncelle(kit_[i], simdiMs);
  if (acilisBekleniyor_ && farkMs(simdiMs, yuklemeMs_) >= kAcilisBeklemeMs) {
    acilisBekleniyor_ = false;
  }
  aranan_ = aranan(simdiMs);  // süresi dolduysa biter
  bilgiKazazede_ = ekranBilgisi(simdiMs).bilgiKazazede;
}

void Canta::yasSec(int kazazede, Yas yas) { ::yasSec(kit_[kazazede], yas); }

void Canta::olayDokun(int kazazede, Oyku o) {
  Kazazede& k = kit_[kazazede];
  oykuYaz(k, o, !oykuVar(k, o));
}

void Canta::bakildi(int kazazede, uint32_t simdiMs) {
  ::bakildi(kit_[kazazede], simdiMs);
  if (aranan_ == kazazede) aranan_ = -1;
}

void Canta::baskaYok(uint32_t simdiMs) { bakilanAdet_ = kullanilan(simdiMs); }

void Canta::bulDokun(int kazazede, uint32_t simdiMs) {
  if (aranan(simdiMs) == kazazede) {
    aranan_ = -1;
    return;
  }
  aranan_ = kazazede;
  bulMs_ = simdiMs;
}

int Canta::aranan(uint32_t simdiMs) const {
  if (aranan_ >= 0 && farkMs(simdiMs, bulMs_) < kBulMs) return aranan_;
  return -1;
}

bool Canta::ulasilir(int kazazede, uint32_t simdiMs) const {
  const SensorDurumu d = kit_[kazazede].bileklik.durum(simdiMs);
  return d != SensorDurumu::BagliDegil && d != SensorDurumu::Kayip;
}

int Canta::dugmeAl() {
  const int k = dugme_;
  dugme_ = -1;
  return k;
}

void Canta::bilgiErtele(int kazazede) {
  ++kit_[kazazede].bilgi.ertelendi;
  bilgiKazazede_ = -1;  // sıradaki yeniden seçilir
}

void Canta::yeniOlay() {
  for (int i = 0; i < kKitBoyu; ++i) kit_[i] = Kazazede();
  bakilanAdet_ = 0;
  dugme_ = -1;
  aranan_ = -1;
  bilgiKazazede_ = -1;
  acilisBekleniyor_ = false;
}

bool Canta::yukle(uint32_t simdiMs, const char* dosya) {
  if (!kitYukle(kit_, kKitBoyu, kitNo_, simdiMs, dosya)) return false;
  acilisBekleniyor_ = true;
  yuklemeMs_ = simdiMs;
  return true;
}

int Canta::kullanilan(uint32_t simdiMs) const {
  int n = 0;
  for (int i = 0; i < kKitBoyu; ++i) {
    if (kullanimda(kit_[i], simdiMs)) ++n;
  }
  return n;
}

// Yeniden açılışın ilk dakikasında sensör sorunu atlanır (canta.h, "Yeniden açılış").
bool Canta::siradaki(uint32_t simdiMs, SiraOgesi& o) const {
  SiraOgesi sira[kKitBoyu];
  const int n = siraHazirla(kit_, kKitBoyu, simdiMs, sira);
  const bool acilis = acilisBekleniyor_ && farkMs(simdiMs, yuklemeMs_) < kAcilisBeklemeMs;
  for (int i = 0; i < n; ++i) {
    if (acilis && sira[i].sebep == Sebep::Sensor) continue;
    o = sira[i];
    return true;
  }
  return false;
}

EkranBilgisi Canta::ekranBilgisi(uint32_t simdiMs) const {
  EkranBilgisi e;
  SiraOgesi o;
  if (siradaki(simdiMs, o)) {
    e.siraVar = true;
    e.siraKazazede = o.kazazede;
    e.sebep = o.sebep;
    e.siraRenk = o.renk;
    return e;
  }
  const int adet = kullanilan(simdiMs);
  if (adet > bakilanAdet_ && adet < kKitBoyu) e.baskaSor = true;
  else e.bilgiKazazede = bilgiSirasi(kit_, kKitBoyu, simdiMs, bilgiKazazede_);
  return e;
}

int Canta::yanipSonMesajiHazirla(uint32_t simdiMs, uint8_t m[]) const {
  SiraOgesi o;
  if (aranan(simdiMs) >= 0) return 0;  // aranan bileklikle karışmasın
  if (!siradaki(simdiMs, o)) return 0;
  return yanipSonMesaji(kitNo_, o.kazazede, m);
}

int Canta::bulMesajiHazirla(uint32_t simdiMs, uint8_t m[]) const {
  const int k = aranan(simdiMs);
  if (k < 0) return 0;
  return bulMesaji(kitNo_, k, m);
}

Degerler Canta::degerler(int kazazede, uint32_t simdiMs) const {
  const Kazazede& k = kit_[kazazede];
  Degerler d;
  d.renk = kazazedeKarari(k, simdiMs).renk;
  const Bulgular b = anlikBulgular(k, simdiMs);
  if (b.nabizVar == Cevap::Evet) d.nabiz = b.nabizHizi;
  d.nabizVar = b.nabizVar;
  d.spo2 = b.spo2;
  d.bileklik = bilekDurumu(k, simdiMs);
  d.parmak = k.parmak.durum(simdiMs);
  return d;
}

int Canta::durumMesajiHazirla(int kazazede, uint32_t simdiMs, uint8_t m[]) const {
  if (kazazede < 0 || kazazede >= kKitBoyu) return 0;
  if (!kullanimda(kit_[kazazede], simdiMs)) return 0;
  return durumMesaji(kitNo_, kazazede, degerler(kazazede, simdiMs), m);
}
