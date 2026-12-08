// Triyaj motoru. Kurallar ve kaynaklar triyaj.h dosyasının başında.

#include "triyaj.h"

namespace {

enum class Durum { Bilinmiyor, Normal, Anormal, Kritik };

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

// "Nefes yok" buraya gelmez: triyaj() onu önce kırmızı yapar.
Deger solunum(const Bulgular& b, const Esikler& e) {
  if (b.nefesAliyor == Cevap::Bilinmiyor) return {Adim::Solunum, Durum::Bilinmiyor};
  // -1 ölçülmedi demek. 0 ise "nefes alıyor" bilgisiyle çelişir: yeniden ölçülmeli.
  if (b.solunumHizi <= 0) return {Adim::SolunumHizi, Durum::Bilinmiyor};
  return {Adim::SolunumHizi, siniflandir(b.solunumHizi, solunumAraligi(b.yas, e))};
}

Deger dolasim(const Bulgular& b, const Esikler& e) {
  if (b.nabizVar == Cevap::Bilinmiyor) return {Adim::Dolasim, Durum::Bilinmiyor};
  if (b.nabizVar == Cevap::Hayir) return {Adim::Dolasim, Durum::Kritik};
  if (b.nabizHizi <= 0) return {Adim::Dolasim, Durum::Bilinmiyor};
  return {Adim::Dolasim, siniflandir(b.nabizHizi, nabizAraligi(b.yas, e))};
}

Deger bilinc(const Bulgular& b) {
  if (b.yas == Yas::Yetiskin) {  // START: basit bir komuta uyuyor mu?
    switch (b.komutaUyuyor) {
      case Cevap::Evet:  return {Adim::Bilinc, Durum::Normal};
      case Cevap::Hayir: return {Adim::Bilinc, Durum::Kritik};
      default:           return {Adim::Bilinc, Durum::Bilinmiyor};
    }
  }
  switch (b.avpu) {  // çocuk ve bebek: AVPU (JumpSTART)
    case Avpu::Uyanik:         return {Adim::Bilinc, Durum::Normal};
    case Avpu::Sese:           return {Adim::Bilinc, Durum::Anormal};
    case Avpu::AgriyaUygun:    return {Adim::Bilinc, Durum::Anormal};
    case Avpu::AgriyaUygunsuz: return {Adim::Bilinc, Durum::Kritik};
    case Avpu::Tepkisiz:       return {Adim::Bilinc, Durum::Kritik};
    default:                   return {Adim::Bilinc, Durum::Bilinmiyor};
  }
}

}  // namespace

// Adımlar: (1) nefes yoksa kırmızı; (2) üç değerin her birini normal, anormal, kritik ya da
// bilinmiyor diye sınıflandır; (3) üçü de biliniyorsa kuralı uygula; (4) biri eksikse renk
// eksik değere bağlı değilse yine ver, bağlıysa "belirsiz" de ve eksik değeri iste.
Karar triyaj(const Bulgular& b, const Esikler& e) {
  if (b.nefesAliyor == Cevap::Hayir) return {Renk::Kirmizi, Adim::Solunum};

  const Deger degerler[] = {solunum(b, e), dolasim(b, e), bilinc(b)};
  Adim ilkBilinmeyen = Adim::Hicbiri;  // personelden istenecek ilk eksik
  Adim ilkBozuk = Adim::Hicbiri;       // normal olmayan ilk değer: sarının sebebi
  Adim ilkKritik = Adim::Hicbiri;      // uyarı
  bool hepsiKritik = true;             // bilinen değerlerin hepsi
  bool hepsiNormal = true;
  for (const Deger& d : degerler) {
    if (d.durum == Durum::Bilinmiyor) {
      if (ilkBilinmeyen == Adim::Hicbiri) ilkBilinmeyen = d.adim;
      continue;
    }
    if (d.durum != Durum::Kritik) hepsiKritik = false;
    if (d.durum != Durum::Normal) {
      hepsiNormal = false;
      if (ilkBozuk == Adim::Hicbiri) ilkBozuk = d.adim;
    }
    if (d.durum == Durum::Kritik && ilkKritik == Adim::Hicbiri) ilkKritik = d.adim;
  }

  if (ilkBilinmeyen == Adim::Hicbiri) {  // üç değer de biliniyor
    if (hepsiKritik) return {Renk::Kirmizi, Adim::Hicbiri};
    if (hepsiNormal) return {Renk::Yesil, Adim::Hicbiri};
    return {Renk::Sari, ilkBozuk, ilkKritik};
  }

  // Bir değer eksik. Kırmızı hâlâ olabilir mi? Nefes bilinmiyorsa "nefes yok" çıkabilir;
  // bilinen değerlerin hepsi kritikse eksikler de kritik çıkabilir. Yeşil, bilinen
  // değerlerin hepsi normalse olabilir. İkisi de olamıyorsa renk sarıdır.
  // Örnek: nefes alıyor ama hızı henüz ölçülmedi; nabız 140 (kritik), bilinç normal.
  // Bilinç normal olduğu için kırmızı olamaz, nabız kritik olduğu için yeşil olamaz:
  // nefes hızı ne çıkarsa çıksın renk sarı, beklemeye gerek yok.
  const bool kirmiziOlabilir = b.nefesAliyor == Cevap::Bilinmiyor || hepsiKritik;
  const bool yesilOlabilir = hepsiNormal;
  if (!kirmiziOlabilir && !yesilOlabilir) return {Renk::Sari, ilkBozuk, ilkKritik};
  return {Renk::Belirsiz, ilkBilinmeyen, ilkKritik};
}
