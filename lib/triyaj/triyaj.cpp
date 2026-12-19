// Triyaj motoru. Kurallar ve kaynaklar triyaj.h dosyasının başında.

#include "triyaj.h"

const Aralik& solunumAraligi(Yas y, const Esikler& e) {
  switch (y) {
    case Yas::Cocuk: return e.cocukSolunum;
    case Yas::Bebek: return e.bebekSolunum;
    default:         return e.yetiskinSolunum;
  }
}

const Aralik& nabizAraligi(Yas y, const Esikler& e) {
  switch (y) {
    case Yas::Cocuk: return e.cocukNabiz;
    case Yas::Bebek: return e.bebekNabiz;
    default:         return e.yetiskinNabiz;
  }
}

namespace {

// Bir değerin durumu ve eksikse ya da bozuksa hangi adım olduğu.
struct Deger {
  Adim adim;
  Durum durum;
};

Durum siniflandir(int v, const Aralik& a) {
  if (v < a.kritikAlt || v > a.kritikUst) return Durum::Kritik;
  if (v >= a.normalAlt && v <= a.normalUst) return Durum::Normal;
  return Durum::Anormal;
}

Deger solunum(const Bulgular& b, const Esikler& e) {
  if (b.nefesAliyor == Cevap::Hayir || b.nefesDurdu) return {Adim::Solunum, Durum::Kritik};
  if (b.nefesAliyor == Cevap::Bilinmiyor) return {Adim::Solunum, Durum::Bilinmiyor};
  // -1 ölçülmedi demek. 0 ise "nefes alıyor" bilgisiyle çelişir: yeniden ölçülmeli.
  if (b.solunumHizi <= 0) return {Adim::SolunumHizi, Durum::Bilinmiyor};
  const Deger hiz = {Adim::SolunumHizi, siniflandir(b.solunumHizi, solunumAraligi(b.yas, e))};
  if (hiz.durum == Durum::Kritik) return hiz;
  // JumpSTART: çocukta ve bebekte düzensiz nefes kritik.
  if (b.nefesDuzensiz && b.yas != Yas::Yetiskin) return {Adim::SolunumDuzeni, Durum::Kritik};
  return hiz;
}

Deger dolasim(const Bulgular& b, const Esikler& e) {
  if (b.nabizVar == Cevap::Bilinmiyor) return {Adim::Dolasim, Durum::Bilinmiyor};
  if (b.nabizVar == Cevap::Hayir) return {Adim::Dolasim, Durum::Kritik};
  if (b.nabizHizi <= 0) return {Adim::Dolasim, Durum::Bilinmiyor};
  return {Adim::Dolasim, siniflandir(b.nabizHizi, nabizAraligi(b.yas, e))};
}

Deger oksijen(const Bulgular& b, const Esikler& e) {
  if (b.spo2 <= 0) return {Adim::Oksijen, Durum::Bilinmiyor};
  return {Adim::Oksijen, siniflandir(b.spo2, e.oksijen)};
}

}  // namespace

// Adımlar sırayla: (1) nefes de nabız da yoksa mor; (2) bir değer kritikse
// kırmızı; (3) bir değer eksikse belirsiz, çünkü o değer kritik çıkabilir; (4) bir değer
// normal değilse sarı; (5) hepsi normalse yeşil.
Karar triyaj(const Bulgular& b, const Esikler& e) {
  if (b.nefesAliyor == Cevap::Hayir && b.nabizVar == Cevap::Hayir) {
    return {Renk::Mor, Adim::Hicbiri};
  }

  const Deger degerler[] = {solunum(b, e), dolasim(b, e), oksijen(b, e)};
  for (const Deger& d : degerler) {
    if (d.durum == Durum::Kritik) return {Renk::Kirmizi, d.adim};
  }
  for (const Deger& d : degerler) {
    if (d.durum == Durum::Bilinmiyor) return {Renk::Belirsiz, d.adim};
  }
  for (const Deger& d : degerler) {
    if (d.durum != Durum::Normal) return {Renk::Sari, d.adim};
  }
  return {Renk::Yesil, Adim::Hicbiri};
}

DegerDurumlari degerDurumlari(const Bulgular& b, const Esikler& e) {
  return {solunum(b, e).durum, dolasim(b, e).durum, oksijen(b, e).durum};
}
