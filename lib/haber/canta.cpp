// Çanta ünitesi. Kurallar canta.h dosyasının başında.

#include "canta.h"

Canta::Canta(int kitNo) : kitNo_(kitNo) {}

bool Canta::mesajAl(const uint8_t m[], int uzunluk, uint32_t simdiMs) {
  MesajTuru tur = MesajTuru::Dugme;
  int kit = 0;
  int kazazede = -1;
  if (!baslikOku(m, uzunluk, tur, kit, kazazede)) return false;  // bozuk mesaj
  if (kit != kitNo_) return false;                               // başka kitin mesajı

  // Kazazedeye ait olmayan mesajlar.
  if (tur == MesajTuru::Bakilmamis) return bakilmamisOku(m, bakilmamisVar_);
  if (tur == MesajTuru::QrIste) {
    if (kazazede >= kKitBoyu) return false;
    qrHazirla(kazazede, simdiMs);  // -1: olay özeti
    return true;
  }
  if (tur == MesajTuru::TestIste) {
    if (kazazede >= kKitBoyu) return false;
    testKazazede_ = kazazede;  // -1: test bitti
    return true;
  }

  if (kazazede < 0 || kazazede >= kKitBoyu) return false;  // kitte olmayan kazazede
  switch (tur) {
    case MesajTuru::Bileklik:
    case MesajTuru::Solunum:
      return sensorOkumasi(tur, kazazede, m, simdiMs);
    case MesajTuru::Dugme:
      return dugme(kazazede, simdiMs);
    case MesajTuru::Giris:
      return giris(kazazede, m, simdiMs);
    case MesajTuru::Oyku:
      return oyku(kazazede, m);
    case MesajTuru::Goz:
      return goz(kazazede, m, simdiMs);
    default:
      return false;  // çantaya gelmeyen tür: Ekran, QrParca, YanipSon
  }
}

// Okumanın zamanı mesajın geldiği an.
bool Canta::sensorOkumasi(MesajTuru tur, int kazazede, const uint8_t m[], uint32_t simdiMs) {
  Kazazede& k = kit_[kazazede];
  if (tur == MesajTuru::Bileklik) {
    BileklikOkuma o;
    if (!bileklikOku(m, simdiMs, o)) return false;
    k.bileklik.ekle(o);
  } else {
    KanulOkuma o;
    if (!solunumOku(m, simdiMs, o)) return false;
    k.solunum.ekle(o);
  }
  return true;
}

bool Canta::dugme(int kazazede, uint32_t simdiMs) {
  if (ziyaretSuruyor()) {
    if (kazazede == ziyaretKazazede_) return false;  // aynı düğme iki kez: yok sayılır
    ziyaret_->atla(simdiMs);  // personel başka kazazedeye geçti: bilinenler kayda yazılır
  }
  ziyaret_.emplace(kit_[kazazede], simdiMs);  // eski ziyaret silinir, yenisi başlar
  ziyaretKazazede_ = kazazede;
  return true;
}

bool Canta::giris(int kazazede, const uint8_t m[], uint32_t simdiMs) {
  Ekran ekran = Ekran::Bitti;
  Giris g = Giris::Atla;
  Yas yas = Yas::Yetiskin;
  if (!girisOku(m, ekran, g, yas)) return false;
  // Yalnız sürmekte olan ziyarete ve onun şu anki ekranına.
  if (!ziyaretSuruyor()) return false;
  if (kazazede != ziyaretKazazede_ || ekran != ziyaret_->ekran()) return false;

  Ziyaret& z = *ziyaret_;
  switch (g) {
    case Giris::Tur: z.tur(yas, simdiMs); break;
    case Giris::Atla: z.atla(simdiMs); break;
    case Giris::YasSor: z.yasSor(); break;
  }
  return true;
}

bool Canta::goz(int kazazede, const uint8_t m[], uint32_t simdiMs) {
  GozTepkisi g = GozTepkisi::Bilinmiyor;
  if (!gozOku(m, g)) return false;
  Kazazede& k = kit_[kazazede];
  const bool ayniOlcum = k.gozHaberVar && farkMs(simdiMs, k.gozHaberMs) < 1000;
  k.gozHaberVar = true;
  k.gozHaberMs = simdiMs;
  if (ziyaretSuruyor() && kazazede == ziyaretKazazede_) {
    ziyaret_->goz(g, simdiMs);
    return true;
  }
  if (!k.olculdu) return false;  // ilk ziyaretin göz adımında yeniden ölçülür
  if (!ayniOlcum) gozSonucuYaz(k, g, simdiMs);
  return true;
}

bool Canta::oyku(int kazazede, const uint8_t m[]) {
  Oyku o = Oyku::Dusme;
  bool var = false;
  if (!oykuOku(m, o, var)) return false;
  oykuYaz(kit_[kazazede], o, var);
  return true;
}

void Canta::saniye(uint32_t simdiMs) {
  for (int i = 0; i < kKitBoyu; ++i) kazazedeGuncelle(kit_[i], simdiMs);
  if (ziyaretSuruyor()) ziyaret_->guncelle(simdiMs);
  if (acilisBekleniyor_ && farkMs(simdiMs, yuklemeMs_) >= kAcilisBeklemeMs) {
    acilisBekleniyor_ = false;
  }
}

void Canta::yeniOlay() {
  ziyaret_.reset();  // önce ziyaret: kazazedeye bağlı
  ziyaretKazazede_ = -1;
  for (int i = 0; i < kKitBoyu; ++i) {
    kit_[i] = Kazazede();
    gozIstendi_[i] = false;
  }
  bakilmamisVar_ = false;
  qrYazi_[0] = '\0';
  qrUzunluk_ = 0;
  qrKazazede_ = -1;
  testKazazede_ = -1;
  acilisBekleniyor_ = false;
}

bool Canta::yukle(uint32_t simdiMs, const char* dosya) {
  if (!kitYukle(kit_, kKitBoyu, kitNo_, simdiMs, dosya)) return false;
  acilisBekleniyor_ = true;
  yuklemeMs_ = simdiMs;
  return true;
}

bool Canta::ziyaretSuruyor() const {
  return ziyaret_.has_value() && ziyaret_->ekran() != Ekran::Bitti;
}

// Sürmekte olan ziyaretin kazazedesi atlanır: personel zaten onun başında. Yeniden
// açılışın ilk dakikasında sensör sorunu ve göz zamanı da atlanır (canta.h, "Yeniden açılış").
bool Canta::siradaki(uint32_t simdiMs, SiraOgesi& o) const {
  SiraOgesi sira[kKitBoyu + 1];
  const int n = siraHazirla(kit_, kKitBoyu, bakilmamisVar_, simdiMs, sira);
  const bool acilis = acilisBekleniyor_ && farkMs(simdiMs, yuklemeMs_) < kAcilisBeklemeMs;
  for (int i = 0; i < n; ++i) {
    const bool basinda = ziyaretSuruyor() && sira[i].kazazede == ziyaretKazazede_;
    const bool acilisIsi = sira[i].sebep == Sebep::Sensor || sira[i].sebep == Sebep::Goz;
    const bool bekler = acilis && acilisIsi;
    if (!basinda && !bekler) {
      o = sira[i];
      return true;
    }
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
  }
  if (ziyaret_.has_value()) {
    e.ziyaretKazazede = ziyaretKazazede_;
    e.ekran = ziyaret_->ekran();
    e.karar = ziyaret_->karar(simdiMs);
  }
  const int32_t kalanMs = kalanSureMs(kit_, kKitBoyu, simdiMs);
  if (kalanMs >= 0) e.kalanSn = kalanMs / 1000;
  int deger = 1;  // bilekliğin değeri: H01 1, H02 2, H03 4...
  for (int i = 0; i < kKitBoyu; ++i) {
    if (kullanimda(kit_[i], simdiMs)) e.kullanilan += deger;
    deger = deger * 2;
  }
  return e;
}

int Canta::ekranMesajiHazirla(uint32_t simdiMs, uint8_t m[]) const {
  return ekranMesaji(kitNo_, ekranBilgisi(simdiMs), m);
}

int Canta::yanipSonMesajiHazirla(uint32_t simdiMs, uint8_t m[]) const {
  SiraOgesi o;
  if (!siradaki(simdiMs, o)) return 0;
  if (o.kazazede < 0) return 0;  // yeni kazazede: henüz bilekliği yok
  return yanipSonMesaji(kitNo_, o.kazazede, m);
}

void Canta::qrHazirla(int kazazede, uint32_t simdiMs) {
  int n = 0;
  if (kazazede < 0) {
    n = olayOzeti(kit_, kKitBoyu, kitNo_, simdiMs, qrYazi_, sizeof qrYazi_);
  } else {
    n = kazazedeMetni(kit_[kazazede], kitNo_, kazazede, simdiMs, qrYazi_, sizeof qrYazi_);
  }
  if (n < 0) n = 0;  // metin sığmadı: QR yok
  qrUzunluk_ = n;
  qrKazazede_ = kazazede;
  qrMetinNo_ = (qrMetinNo_ + 1) % 256;
}

// Kazazedenin anlık rengi ve değerleri.
Degerler Canta::degerler(int kazazede, uint32_t simdiMs) const {
  const Kazazede& k = kit_[kazazede];
  Degerler d;
  d.renk = kazazedeKarari(k, simdiMs).renk;
  d.nabiz = k.bileklik.nabiz(simdiMs);
  d.spo2 = k.bileklik.spo2(simdiMs);
  d.nefesHizi = k.solunum.solunumHizi();
  d.nefesAliyor = k.solunum.nefesAliyor();
  d.bileklik = k.bileklik.durum(simdiMs);
  d.solunum = k.solunum.durum(simdiMs);
  return d;
}

int Canta::degerMesajiHazirla(uint32_t simdiMs, uint8_t m[]) const {
  if (testKazazede_ < 0) return 0;  // test modu kapalı
  return degerMesaji(kitNo_, testKazazede_, degerler(testKazazede_, simdiMs), m);
}

int Canta::durumMesajiHazirla(int kazazede, uint32_t simdiMs, uint8_t m[]) const {
  if (kazazede < 0 || kazazede >= kKitBoyu) return 0;
  if (!kullanimda(kit_[kazazede], simdiMs)) return 0;
  const bool ziyarette = ziyaretSuruyor() && ziyaretKazazede_ == kazazede;
  return durumMesaji(kitNo_, kazazede, degerler(kazazede, simdiMs), ziyarette, m);
}

int Canta::gozIsteMesajiHazirla(int kazazede, uint32_t simdiMs, uint8_t m[]) {
  if (kazazede < 0 || kazazede >= kKitBoyu) return 0;
  int32_t tekrar = kGozTekrarMs;
  if (ziyaretSuruyor() && kazazede == ziyaretKazazede_) {
    if (ziyaret_->ekran() != Ekran::GozOlc) return 0;
    tekrar = kGozZiyaretTekrarMs;
  } else if (!gozIstenmeli(kit_[kazazede], simdiMs)) {
    return 0;
  }
  if (gozIstendi_[kazazede] && farkMs(simdiMs, gozIstekMs_[kazazede]) < tekrar) return 0;
  gozIstendi_[kazazede] = true;
  gozIstekMs_[kazazede] = simdiMs;
  return gozIsteMesaji(kitNo_, kazazede, m);
}

int Canta::qrParcaAdedi() const { return qrParcaSayisi(qrUzunluk_); }

int Canta::qrParcaMesajiHazirla(int parca, uint8_t m[]) const {
  return qrParcaMesaji(kitNo_, qrKazazede_, qrMetinNo_, qrYazi_, qrUzunluk_, parca, m);
}
