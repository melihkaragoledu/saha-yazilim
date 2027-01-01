#include "akis.h"

namespace {

int ortalama(long toplam, int adet) { return static_cast<int>((toplam + adet / 2) / adet); }

// Cihaz takılı ve okuma gönderiyor.
bool takili(SensorDurumu d) {
  return d == SensorDurumu::Okuyor || d == SensorDurumu::Gecerli || d == SensorDurumu::Kararsiz;
}

// Bir değer eksikse kırmızı dışında renk verilmez (ilk değerler beklenirken).
Karar beklerkenKarar(const Bulgular& b) {
  const Karar karar = triyaj(b);
  if (degerEksik(b) && karar.renk != Renk::Kirmizi) return {Renk::Belirsiz, karar.adim};
  return karar;
}

// Nabızsız geçen süre: yalnız bilek ya da parmak cihazı takılıyken sayılır.
void nabizsizSay(Kazazede& k, uint32_t simdiMs) {
  const Bulgular& b = k.bulgular;
  if (b.nabizVar == Cevap::Evet) {
    k.nabizsiz = false;
    k.nabizsizUzun = false;
    return;
  }
  const bool cihazVar = takili(k.bileklik.durum(simdiMs)) || takili(k.parmak.durum(simdiMs));
  if (b.nabizVar != Cevap::Hayir || !cihazVar) {
    k.nabizsiz = false;
    return;
  }
  k.nabizDurduGoruldu = true;
  if (!k.nabizsiz) {
    k.nabizsiz = true;
    k.nabizsizBasMs = simdiMs;
  }
  if (farkMs(simdiMs, k.nabizsizBasMs) >= kMorMs) k.nabizsizUzun = true;
}

// a, b'den kötü mü (kırmızı, sarı, yeşil)?
bool dahaKotu(Renk a, Renk b) {
  if (a == Renk::Kirmizi) return b == Renk::Sari || b == Renk::Yesil;
  return a == Renk::Sari && b == Renk::Yesil;
}

// Son kKotuRenkMs içindeki en kötü renk. Değeri eksik olduğu için sarı olan sayılmaz.
void kotuRengiIzle(Kazazede& k, Renk renk, uint32_t simdiMs) {
  if (renk == Renk::Sari && degerEksik(k.bulgular)) return;
  const bool eski = farkMs(simdiMs, k.kotuRenkMs) > kKotuRenkMs;
  if (!eski && dahaKotu(k.kotuRenk, renk)) return;
  k.kotuRenk = renk;
  k.kotuRenkMs = simdiMs;
}

// Personel kırmızı görmüştü, bir süredir kırmızı değil: yeniden kırmızı olursa personel yine
// çağrılsın. Sarı yazılır: sarıda kalırsa çağrılmaz, personel daha kötüsünü görmüştü.
void duzelmeyiIzle(Kazazede& k, Renk renk, uint32_t simdiMs) {
  const bool duzgun = renk == Renk::Sari || renk == Renk::Yesil;
  if (!k.olculdu || k.bakisRengi != Renk::Kirmizi || !duzgun) {
    k.duzeliyor = false;
    return;
  }
  if (!k.duzeliyor) {
    k.duzeliyor = true;
    k.duzelmeBasMs = simdiMs;
  }
  if (farkMs(simdiMs, k.duzelmeBasMs) >= kDuzelmeMs) k.bakisRengi = Renk::Sari;
}

// Yeni dakika: toplamlar sıfırlanır.
void dakikaBaslat(DakikaToplami& d, uint32_t basMs) {
  d.basMs = basMs;
  d.nabizToplam = 0;
  d.nabizAdet = 0;
  d.spo2Toplam = 0;
  d.spo2Adet = 0;
  d.nabizYok = false;
}

// Dakikalar cihazlardan biri ilk okumayı gönderince başlar. Döner: dakikalar sayılıyor mu.
bool dakikalarBasladi(Kazazede& k, uint32_t simdiMs) {
  DakikaToplami& d = k.dakika;
  if (d.basladi) return true;
  if (k.bileklik.durum(simdiMs) == SensorDurumu::BagliDegil &&
      k.parmak.durum(simdiMs) == SensorDurumu::BagliDegil) {
    return false;
  }
  d.basladi = true;
  d.basMs = simdiMs;
  return true;
}

// Biten dakikanın toplamlarından kaydı: ortalamalar ve işaret. Renk ayrıca.
DakikaKaydi toplamlardanKayit(const DakikaToplami& d) {
  DakikaKaydi r;
  r.bitisMs = d.basMs + static_cast<uint32_t>(kDakikaMs);
  if (d.nabizAdet > 0) r.nabiz = ortalama(d.nabizToplam, d.nabizAdet);
  if (d.spo2Adet > 0) r.spo2 = ortalama(d.spo2Toplam, d.spo2Adet);
  r.nabizYok = d.nabizYok;
  return r;
}

// Biten dakikalar kayda girer. Çağrılar bir süre kesildiyse birden çok dakika biter.
void bitenDakikalariKaydet(Kazazede& k, uint32_t simdiMs) {
  DakikaToplami& d = k.dakika;
  while (farkMs(simdiMs, d.basMs) >= kDakikaMs) {
    DakikaKaydi r = toplamlardanKayit(d);
    // Renk yalnız şu an biten dakikaya yazılır; çağrılar kesildiyse aradaki dakikalarda
    // bilinmiyor kalır.
    if (farkMs(simdiMs, r.bitisMs) < kDakikaMs) r.renk = kazazedeKarari(k, simdiMs).renk;
    k.gecmis.ekle(r);
    dakikaBaslat(d, r.bitisMs);
  }
}

// Bu anın değerleri sürmekte olan dakikaya eklenir.
void anlikDegerleriEkle(Kazazede& k) {
  DakikaToplami& d = k.dakika;
  const Bulgular& b = k.bulgular;
  if (b.nabizVar == Cevap::Evet) {
    d.nabizToplam += b.nabizHizi;
    ++d.nabizAdet;
  } else if (b.nabizVar == Cevap::Hayir) {
    d.nabizYok = true;
  }
  if (b.spo2 >= 0) {
    d.spo2Toplam += b.spo2;
    ++d.spo2Adet;
  }
}

}  // namespace

Bulgular anlikBulgular(const Kazazede& k, uint32_t simdiMs) {
  Bulgular b;
  b.yas = k.bulgular.yas;
  b.nabizsizUzun = k.nabizsizUzun;
  const Cevap parmakta = k.parmak.nabizVar(simdiMs);
  const Cevap bilekte = k.bileklik.nabizVar(simdiMs);
  // Parmağın değeri eski (o an ölçemiyor), bileğinki yeni mi?
  const bool bilekYeni = bilekte == Cevap::Evet &&
                         k.bileklik.durum(simdiMs) == SensorDurumu::Gecerli &&
                         k.parmak.durum(simdiMs) != SensorDurumu::Gecerli;
  if (parmakta == Cevap::Evet && !bilekYeni) {
    b.nabizVar = Cevap::Evet;
    b.nabizHizi = k.parmak.nabiz(simdiMs);
  } else if (bilekte == Cevap::Evet) {
    b.nabizVar = Cevap::Evet;
    b.nabizHizi = k.bileklik.nabiz(simdiMs);
  } else if (bilekte == Cevap::Hayir) {
    b.nabizVar = Cevap::Hayir;
  } else if (parmakta == Cevap::Hayir && !takili(k.bileklik.durum(simdiMs)) && k.sonOksijen > 0) {
    b.nabizVar = Cevap::Hayir;  // bilek takılı değil; parmak bulduğu nabzı kaybetti
  }
  if (b.nabizVar != Cevap::Hayir) b.spo2 = k.parmak.spo2(simdiMs);
  return b;
}

SensorDurumu bilekDurumu(const Kazazede& k, uint32_t simdiMs) {
  const SensorDurumu d = k.bileklik.durum(simdiMs);
  const bool kaydi = k.bileklik.nabizVar(simdiMs) == Cevap::Hayir &&
                     k.parmak.nabizVar(simdiMs) == Cevap::Evet;
  return takili(d) && kaydi ? SensorDurumu::TemasYok : d;
}

bool bilekOlcmuyor(const Kazazede& k, uint32_t simdiMs) {
  return k.bileklik.nabizVar(simdiMs) == Cevap::Bilinmiyor || !takili(bilekDurumu(k, simdiMs));
}

bool parmakOlcmuyor(const Kazazede& k, uint32_t simdiMs) {
  if (!takili(k.parmak.durum(simdiMs))) return true;
  return k.bulgular.nabizVar != Cevap::Hayir && k.bulgular.spo2 < 0;
}

void Gecmis::ekle(const DakikaKaydi& d) {
  kayitlar_[yaz_] = d;
  yaz_ = (yaz_ + 1) % kKapasite;
  if (adet_ < kKapasite) ++adet_;
  ++toplam_;
}

// Kayıtlar dairesel dizide: dolunca yazma başa döner. En eski kayıt yaz_ - adet_
// yerinde; kKapasite eklemek sonucun eksiye düşmemesi için.
const DakikaKaydi& Gecmis::kayit(int i) const {
  return kayitlar_[(yaz_ - adet_ + i + kKapasite) % kKapasite];
}

void kazazedeGuncelle(Kazazede& k, uint32_t simdiMs) {
  k.bulgular = anlikBulgular(k, simdiMs);
  nabizsizSay(k, simdiMs);
  k.bulgular.nabizsizUzun = k.nabizsizUzun;
  if (k.bulgular.nabizVar == Cevap::Evet) k.nabizVardi = true;
  if (k.bulgular.nabizHizi > 0) k.sonNabiz = k.bulgular.nabizHizi;
  if (k.bulgular.spo2 > 0) k.sonOksijen = k.bulgular.spo2;
  if (!bilekOlcmuyor(k, simdiMs)) k.bilekSorunuGoruldu = false;
  if (!parmakOlcmuyor(k, simdiMs)) k.parmakSorunuGoruldu = false;
  const Renk renk = kazazedeKarari(k, simdiMs).renk;
  kotuRengiIzle(k, renk, simdiMs);
  duzelmeyiIzle(k, renk, simdiMs);
  if (dakikalarBasladi(k, simdiMs)) {
    bitenDakikalariKaydet(k, simdiMs);
    anlikDegerleriEkle(k);
  }
}

Karar kazazedeKarari(const Kazazede& k, uint32_t simdiMs) {
  const Bulgular b = anlikBulgular(k, simdiMs);
  if (!k.olculdu) return beklerkenKarar(b);
  return triyaj(b);
}

void yasSec(Kazazede& k, Yas yas) {
  k.bulgular.yas = yas;
  k.turSecildi = true;
  // Hamilelik yalnız yetişkine sorulur: yaş sonradan düzeltildiyse cevabı silinir, soru atlanır.
  const int hamilelik = static_cast<int>(Soru::Hamilelik);
  if (yas != Yas::Yetiskin) {
    k.bilgi.cevap[hamilelik] = SoruCevabi{};
    if (k.bilgi.kalinan == hamilelik) k.bilgi.kalinan = hamilelik + 1;
  }
}

void bakildi(Kazazede& k, uint32_t simdiMs) {
  k.olculdu = true;
  k.sonBakisMs = simdiMs;
  k.bulgular = anlikBulgular(k, simdiMs);
  k.bakisRengi = kazazedeKarari(k, simdiMs).renk;
  if (farkMs(simdiMs, k.kotuRenkMs) <= kKotuRenkMs && k.bakisRengi != Renk::Belirsiz &&
      dahaKotu(k.kotuRenk, k.bakisRengi)) {
    k.bakisRengi = k.kotuRenk;
  }
  k.bakistaNabizYok = k.bulgular.nabizVar == Cevap::Hayir;
  k.nabizVardi = k.bulgular.nabizVar == Cevap::Evet;
  // Yeni takılan cihazın ilk değeri bekleniyorsa (Okuyor) sorun olup olmadığı belli değildir.
  const bool goruldu = k.bakisRengi != Renk::Belirsiz;
  k.bilekSorunuGoruldu = goruldu && bilekOlcmuyor(k, simdiMs) &&
                         k.bileklik.durum(simdiMs) != SensorDurumu::Okuyor;
  k.parmakSorunuGoruldu = goruldu && parmakOlcmuyor(k, simdiMs) &&
                          k.parmak.durum(simdiMs) != SensorDurumu::Okuyor;
  k.duzeliyor = false;
}
