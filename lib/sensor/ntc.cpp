// Kanüldeki termistörden nefes. Açıklama ntc.h dosyasının başında.

#include "ntc.h"

#include <cmath>

NtcNefes::NtcNefes(const NtcAyarlari& ayar) : ayar_(ayar) {}

float NtcNefes::sicaklikBul(float gerilim) const {
  // Bölücüden termistörün direnci, B değeri formülüyle sıcaklık (kelvin).
  const float direnc = ayar_.sabitDirenc * gerilim / (ayar_.besleme - gerilim);
  const float kelvin25 = 298.15f;
  const float kelvin = 1.0f / (1.0f / kelvin25 + std::log(direnc / ayar_.direnc25) / ayar_.beta);
  return kelvin - 273.15f;
}

bool NtcNefes::ornekEkle(float gerilim) {
  if (gerilim > ayar_.bosGerilim || gerilim < ayar_.kisaGerilim) {
    // Prob takılı değil. Yeniden takılınca ölçüm baştan başlar.
    takili_ = false;
    yaz_ = 0;
    adet_ = 0;
    basladi_ = false;
    yon_ = 0;
    return false;
  }
  takili_ = true;

  // Kısa ortalama: son 0,4 saniyenin sıcaklığı.
  int n = static_cast<int>(ayar_.yumusatmaSn * ayar_.ornekHz + 0.5f);
  if (n < 1) n = 1;
  if (n > kEnFazlaYumusatma) n = kEnFazlaYumusatma;
  son_[yaz_] = sicaklikBul(gerilim);
  yaz_ = (yaz_ + 1) % n;
  if (adet_ < n) ++adet_;
  float toplam = 0;
  for (int i = 0; i < adet_; ++i) toplam += son_[i];
  const float t = toplam / adet_;
  ortalama_ = t;
  if (adet_ < n) return false;  // ortalama için yeterli ölçüm yok

  const float salinim = ayar_.enAzSalinim;
  if (!basladi_) {
    basladi_ = true;
    enCok_ = t;
    enAz_ = t;
    return false;
  }
  if (yon_ == 0) {  // ilk yükselişi ya da inişi bekliyor
    if (t > enCok_) enCok_ = t;
    if (t < enAz_) enAz_ = t;
    if (t > enAz_ + salinim) {
      yon_ = 1;
      enCok_ = t;
    } else if (t < enCok_ - salinim) {
      yon_ = -1;
      enAz_ = t;
    }
    return false;
  }
  if (yon_ == 1) {  // yükseliyor: tepeden geçip yeterince inince bir nefes
    if (t > enCok_) enCok_ = t;
    if (t < enCok_ - salinim) {
      yon_ = -1;
      enAz_ = t;
      return true;
    }
    return false;
  }
  // İniyor: dipten yeterince yükselince yeni nefes başlar.
  if (t < enAz_) enAz_ = t;
  if (t > enAz_ + salinim) {
    yon_ = 1;
    enCok_ = t;
  }
  return false;
}
