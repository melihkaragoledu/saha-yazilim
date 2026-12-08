// Göz maskesi. Kurallar maske.h dosyasının başında.

#include "maske.h"

Maske::Maske(const MaskeAyarlari& ayar) : ayar_(ayar) {}

void Maske::ekle(const MaskeOkuma& o) {
  if (okumaVar_ && farkMs(o.zamanMs, sonMs_) < 0) return;  // geç gelen eski okuma

  // Yeniden takıldıysa ya da okumalar kesildiyse eski değerler artık bu kazazedenin
  // şimdiki durumu değil: ölçüm baştan başlar.
  const bool kesinti = okumaVar_ && farkMs(o.zamanMs, sonMs_) > ayar_.kayipMs;
  const bool yeniTakildi = o.takili && (!takili_ || kesinti);
  okumaVar_ = true;
  sonMs_ = o.zamanMs;
  takili_ = o.takili;
  if (!o.takili) return;  // maske yerinde değil: ölçüm alınmaz
  if (yeniTakildi) {
    sonGoz_ = -1;
    sicaklik_ = -1;
  }

  if (o.goz >= 0) {
    ++olcumSayisi_;
    if (o.goz > 0) ++hareketSayisi_;
    sonGoz_ = 0;
    if (o.goz > 0) sonGoz_ = 1;
  }
  if (o.sicaklik >= 0) sicaklik_ = o.sicaklik;
}

SensorDurumu Maske::durum(uint32_t simdiMs) const {
  if (!okumaVar_) return SensorDurumu::BagliDegil;
  if (farkMs(simdiMs, sonMs_) > ayar_.kayipMs) return SensorDurumu::Kayip;
  if (!takili_) return SensorDurumu::TemasYok;
  if (sonGoz_ >= 0) return SensorDurumu::Gecerli;
  return SensorDurumu::Okuyor;
}

int Maske::sicaklik(uint32_t simdiMs) const {
  const SensorDurumu d = durum(simdiMs);
  if (d != SensorDurumu::Okuyor && d != SensorDurumu::Gecerli) return -1;
  return sicaklik_;
}
