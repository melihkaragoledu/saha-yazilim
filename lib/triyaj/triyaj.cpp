// Triyaj motoru. Kurallar ve kaynaklar triyaj.h dosyasının başında.

#include "triyaj.h"

const Aralik& nabizAraligi(Yas y, const Esikler& e) {
  switch (y) {
    case Yas::Cocuk: return e.cocukNabiz;
    case Yas::Bebek: return e.bebekNabiz;
    default:         return e.yetiskinNabiz;
  }
}

namespace {

Durum siniflandir(int v, const Aralik& a) {
  if (v < a.kritikAlt || v > a.kritikUst) return Durum::Kritik;
  if (v >= a.normalAlt && v <= a.normalUst) return Durum::Normal;
  return Durum::Anormal;
}

Durum nabizDurumu(const Bulgular& b, const Esikler& e) {
  if (b.nabizVar == Cevap::Hayir) return Durum::Kritik;
  if (b.nabizVar == Cevap::Bilinmiyor || b.nabizHizi <= 0) return Durum::Bilinmiyor;
  return siniflandir(b.nabizHizi, nabizAraligi(b.yas, e));
}

Durum oksijenDurumu(const Bulgular& b, const Esikler& e) {
  if (b.nabizVar == Cevap::Hayir || b.spo2 <= 0) return Durum::Bilinmiyor;
  return siniflandir(b.spo2, e.oksijen);
}

}  // namespace

// Adımlar sırayla: (1) nabız uzun süredir yoksa mor; (2) bir değer kritikse kırmızı; (3) iki
// değer de ölçülemiyorsa belirsiz; (4) bir değer normal değilse sarı; (5) biri
// ölçülemiyorsa yine sarı; (6) ikisi de normalse yeşil.
Karar triyaj(const Bulgular& b, const Esikler& e) {
  if (b.nabizVar == Cevap::Hayir && b.nabizsizUzun) return {Renk::Mor, Adim::Dolasim};
  const Durum nabiz = nabizDurumu(b, e);
  const Durum oksijen = oksijenDurumu(b, e);
  if (nabiz == Durum::Kritik) return {Renk::Kirmizi, Adim::Dolasim};
  if (oksijen == Durum::Kritik) return {Renk::Kirmizi, Adim::Oksijen};
  if (nabiz == Durum::Bilinmiyor && oksijen == Durum::Bilinmiyor) {
    return {Renk::Belirsiz, Adim::Hicbiri};
  }
  if (nabiz == Durum::Anormal) return {Renk::Sari, Adim::Dolasim};
  if (oksijen == Durum::Anormal) return {Renk::Sari, Adim::Oksijen};
  if (nabiz == Durum::Bilinmiyor) return {Renk::Sari, Adim::Dolasim};
  if (oksijen == Durum::Bilinmiyor) return {Renk::Sari, Adim::Oksijen};
  return {Renk::Yesil, Adim::Hicbiri};
}

DegerDurumlari degerDurumlari(const Bulgular& b, const Esikler& e) {
  return {nabizDurumu(b, e), oksijenDurumu(b, e)};
}

bool degerEksik(const Bulgular& b) {
  if (b.nabizVar == Cevap::Hayir) return false;
  return b.nabizVar == Cevap::Bilinmiyor || b.nabizHizi <= 0 || b.spo2 <= 0;
}
