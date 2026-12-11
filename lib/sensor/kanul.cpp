// Solunum sensörü. Kurallar kanul.h dosyasının başında.

#include "kanul.h"

namespace {

// sureMs içinde sayılan nefesi dakikadaki nefese çevirir (yuvarlayarak).
int dakikada(int nefes, int32_t sureMs) {
  return static_cast<int>((nefes * 60000L + sureMs / 2) / sureMs);
}

// Pencerede en uzun ara, ortalama aranın (pencere / nefes) kat katından uzunsa düzensiz.
bool duzensizMi(int nefes, int32_t enUzunAraMs, const KanulAyarlari& ayar) {
  if (nefes < ayar.duzensizEnAzNefes) return false;
  const int32_t ortalamaAra = ayar.pencereMs / nefes;
  return enUzunAraMs > ayar.duzensizKat * ortalamaAra;
}

}  // namespace

Kanul::Kanul(const KanulAyarlari& ayar) : ayar_(ayar) {}

void Kanul::baslat() { *this = Kanul(ayar_); }

void Kanul::oturumBaslat(uint32_t zamanMs) {
  oturumBasMs_ = zamanMs;
  pencereBasMs_ = zamanMs;
  oturumNefes_ = 0;
  pencereNefes_ = 0;
  ilkNefes_ = 0;
  ilkDegerVerildi_ = false;
  pencereNefesYok_ = false;
  nefesGoruldu_ = false;
  apne_ = false;
  hiz_ = -1;
  pencereEnUzunAra_ = 0;
  duzensiz_ = false;
}

void Kanul::ekle(const KanulOkuma& o) {
  if (okumaVar_ && farkMs(o.zamanMs, sonMs_) < 0) return;  // geç gelen eski okuma

  // Okumalar bir süre kesildiyse aradaki nefesler bilinmiyor: ölçüm baştan başlar.
  const bool kesinti = okumaVar_ && farkMs(o.zamanMs, sonMs_) > ayar_.kayipMs;
  const bool yeniTakildi = o.takili && (!takili_ || kesinti);
  okumaVar_ = true;
  sonMs_ = o.zamanMs;
  takili_ = o.takili;
  if (!o.takili) return;  // sensör yerinde değil: nefes sayılmaz, "nefes yok" denmez
  if (yeniTakildi) oturumBaslat(o.zamanMs);

  pencereyiKapat(o.zamanMs);
  if (o.nefes) nefesSay(o.zamanMs);
  nefesYokDenetle(o.zamanMs);
  ilkDegeriVer(o.zamanMs);
}

// Pencere doldu: o dakikanın nefesi kaydedilir, sayım sıfırdan başlar. Okumalar
// kayipMs'den uzun kesilirse oturum baştan başladığı için arada en çok bir pencere biter.
void Kanul::pencereyiKapat(uint32_t t) {
  if (farkMs(t, pencereBasMs_) < ayar_.pencereMs) return;
  sonDakika_.bitisMs = pencereBasMs_ + static_cast<uint32_t>(ayar_.pencereMs);
  sonDakika_.nefes = dakikada(pencereNefes_, ayar_.pencereMs);
  sonDakika_.nefesYok = pencereNefesYok_;
  sonDakika_.duzensiz = duzensizMi(pencereNefes_, pencereEnUzunAra_, ayar_);
  ++dakikaSayisi_;
  if (!apne_) {
    hiz_ = sonDakika_.nefes;
    duzensiz_ = sonDakika_.duzensiz;
  }
  pencereBasMs_ = sonDakika_.bitisMs;
  pencereNefes_ = 0;
  pencereEnUzunAra_ = 0;
  pencereNefesYok_ = apne_;  // "nefes yok" sürüyorsa yeni pencerede de görülmüş olur
}

// Sensör bir nefes algıladı. Bir öncekine enKisaAralikMs'den yakın nefes sayılmaz (gürültü).
void Kanul::nefesSay(uint32_t t) {
  if (oturumNefes_ > 0 && farkMs(t, sonNefesMs_) < ayar_.enKisaAralikMs) return;
  if (oturumNefes_ > 0 && farkMs(t, sonNefesMs_) > pencereEnUzunAra_) {
    pencereEnUzunAra_ = farkMs(t, sonNefesMs_);
  }
  ++oturumNefes_;
  ++pencereNefes_;
  sonNefesMs_ = t;
  if (farkMs(t, oturumBasMs_) < ayar_.ilkOlcumMs) ++ilkNefes_;
  if (oturumNefes_ >= ayar_.enAzNefes) nefesGoruldu_ = true;
  if (apne_ && ++apneSonrasiNefes_ >= ayar_.enAzNefes) apne_ = false;  // nefes yeniden başladı
}

// Son nefesten (hiç nefes yoksa oturum başından) beri apneMs geçtiyse "nefes yok".
// "Nefes yok" sürerken yine apneMs nefessiz geçerse sonradan sayılan nefesler sıfırlanır:
// aralarında 20 saniye olan tek tük nefesler (iç çekme) "nefes yeniden başladı" sayılmaz.
void Kanul::nefesYokDenetle(uint32_t t) {
  uint32_t sonHareket = oturumBasMs_;  // hiç nefes yoksa oturum başı
  if (oturumNefes_ > 0) sonHareket = sonNefesMs_;
  if (farkMs(t, sonHareket) < ayar_.apneMs) return;
  apne_ = true;
  apneSonrasiNefes_ = 0;
  pencereNefesYok_ = true;
  hiz_ = -1;  // nefes yeniden başlarsa hız sıradaki dakikanın sonunda gelir
  duzensiz_ = false;
}

// İlk değer: oturumun ilk 30 saniyesindeki nefesler (ilkOlcumMs, pencereMs'den kısa).
void Kanul::ilkDegeriVer(uint32_t t) {
  if (ilkDegerVerildi_ || farkMs(t, oturumBasMs_) < ayar_.ilkOlcumMs) return;
  ilkDegerVerildi_ = true;
  if (!apne_) hiz_ = dakikada(ilkNefes_, ayar_.ilkOlcumMs);
}

SensorDurumu Kanul::durum(uint32_t simdi) const {
  if (!okumaVar_) return SensorDurumu::BagliDegil;
  if (farkMs(simdi, sonMs_) > ayar_.kayipMs) return SensorDurumu::Kayip;
  if (!takili_) return SensorDurumu::TemasYok;
  if (tamam()) return SensorDurumu::Gecerli;
  return SensorDurumu::Okuyor;
}

Cevap Kanul::nefesAliyor() const {
  if (apne_) return Cevap::Hayir;
  if (nefesGoruldu_ || hiz_ > 0) return Cevap::Evet;
  return Cevap::Bilinmiyor;
}

int Kanul::solunumHizi() const { return hiz_; }

bool Kanul::tamam() const { return apne_ || hiz_ >= 0; }

bool Kanul::duzensiz() const { return duzensiz_; }
