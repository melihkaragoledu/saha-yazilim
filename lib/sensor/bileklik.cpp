// Bileklik okumaları. Kurallar bileklik.h dosyasının başında.

#include "bileklik.h"

namespace {

enum class Tur { Iyi, Bulunamadi, Bozuk };

// Tek bir okumanın türü. Bozuk okuma ne "nabız var" ne "nabız yok" kararına katkı verir.
Tur tur(const BileklikOkuma& o, const BileklikAyarlari& a) {
  if (!o.temas || o.kipirdama) return Tur::Bozuk;
  if (o.nabiz == 0 || o.kalite < a.kaliteAlt) return Tur::Bulunamadi;
  if (o.nabiz < a.nabizAlt || o.nabiz > a.nabizUst) return Tur::Bozuk;  // gürültü
  return Tur::Iyi;
}

bool spo2Gecerli(int s) { return s > 0 && s <= 100; }

int ortalama(long toplam, int adet) { return static_cast<int>((toplam + adet / 2) / adet); }

}  // namespace

Bileklik::Bileklik(const BileklikAyarlari& ayar) : ayar_(ayar) {}

// Tampon dairesel: dolunca yazma başa döner. sondan(0) en yeni okuma, sondan(1) ondan
// önceki; kKapasite eklemek sonucun eksiye düşmemesi için.
const BileklikOkuma& Bileklik::sondan(int i) const {
  return tampon_[(yaz_ - 1 - i + kKapasite) % kKapasite];
}

void Bileklik::ekle(const BileklikOkuma& o) {
  if (adet_ > 0 && farkMs(o.zamanMs, sonMs_) < 0) return;  // geç gelen eski okuma

  const bool oncekiTemas = adet_ > 0 && sondan(0).temas;
  // Cihaz bir süre çıkmış ya da kayıptı: eski "nabız var" kararı artık geçerli değil.
  const bool ara = !oncekiTemas || farkMs(o.zamanMs, sonMs_) > ayar_.kayipMs;
  if (ara && karar_ == Cevap::Evet && farkMs(o.zamanMs, kararMs_) > ayar_.cikisMs) {
    karar_ = Cevap::Bilinmiyor;
  }
  if (o.temas && !oncekiTemas) temasMs_ = o.zamanMs;  // bileklik (yeniden) deriye değdi

  tampon_[yaz_] = o;
  yaz_ = (yaz_ + 1) % kKapasite;
  if (adet_ < kKapasite) ++adet_;
  sonMs_ = o.zamanMs;
  anlik_ = degerlendir(o.zamanMs);
}

SensorDurumu Bileklik::degerlendir(uint32_t simdi) {
  if (!sondan(0).temas) return SensorDurumu::TemasYok;
  if (farkMs(simdi, temasMs_) < ayar_.pencereMs) return SensorDurumu::Okuyor;

  // Penceredeki okumaları say (yeniden eskiye).
  int n = 0, iyi = 0, bulunamadi = 0, spo2Adet = 0;
  long nabizToplam = 0, spo2Toplam = 0;
  for (int i = 0; i < adet_; ++i) {
    const BileklikOkuma& o = sondan(i);
    if (farkMs(simdi, o.zamanMs) >= ayar_.pencereMs) break;
    ++n;
    switch (tur(o, ayar_)) {
      case Tur::Iyi:
        ++iyi;
        nabizToplam += o.nabiz;
        if (spo2Gecerli(o.spo2)) {
          ++spo2Adet;
          spo2Toplam += o.spo2;
        }
        break;
      case Tur::Bulunamadi:
        ++bulunamadi;
        break;
      case Tur::Bozuk:
        break;
    }
  }
  // Okuma az: ör. bağlantı bir süre kopup yeni geldi. Az okumayla karar verilmez.
  if (n < ayar_.enAzOkuma) return SensorDurumu::Okuyor;

  if (iyi > 0 && iyi * 100 >= ayar_.nabizVarOrani * n) {
    karar_ = Cevap::Evet;
    kararMs_ = simdi;
    nabiz_ = ortalama(nabizToplam, iyi);
    spo2_ = -1;  // oksijen okunamadı
    if (spo2Adet > 0) spo2_ = ortalama(spo2Toplam, spo2Adet);
    return SensorDurumu::Gecerli;
  }
  if (bulunamadi == n) {
    karar_ = Cevap::Hayir;
    kararMs_ = simdi;
    return SensorDurumu::Gecerli;
  }
  return SensorDurumu::Kararsiz;
}

SensorDurumu Bileklik::durum(uint32_t simdi) const {
  if (adet_ == 0) return SensorDurumu::BagliDegil;
  if (farkMs(simdi, sonMs_) > ayar_.kayipMs) return SensorDurumu::Kayip;
  return anlik_;
}

Cevap Bileklik::nabizVar(uint32_t simdi) const {
  // "Nabız yok", bileklik geçerli bir nabız okuyana kadar kalır (bkz. bileklik.h).
  if (karar_ == Cevap::Hayir) return Cevap::Hayir;
  const SensorDurumu d = durum(simdi);
  int32_t tutma = ayar_.tutmaMs;
  if (d == SensorDurumu::TemasYok || d == SensorDurumu::Kayip) tutma = ayar_.cikisMs;
  if (karar_ == Cevap::Evet && farkMs(simdi, kararMs_) <= tutma) return Cevap::Evet;
  return Cevap::Bilinmiyor;
}

int Bileklik::nabiz(uint32_t simdi) const {
  if (nabizVar(simdi) == Cevap::Evet) return nabiz_;
  return -1;
}

int Bileklik::spo2(uint32_t simdi) const {
  if (nabizVar(simdi) == Cevap::Evet) return spo2_;
  return -1;
}
