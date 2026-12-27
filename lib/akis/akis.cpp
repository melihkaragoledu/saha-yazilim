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

// Değer kesildi: son 5 dakikanın en yüksek ortalamasından belirgin düşük müydü?
// Nabızda beşte bir, oksijende 4 puan (proje kararı; denenip ayarlanacak).
Kesilme nasilKesildi(const Gecmis& g, int son, bool nabiz) {
  int enCok = son;
  for (int i = g.adet() - 1; i >= 0 && i >= g.adet() - 5; --i) {
    const int v = nabiz ? g.kayit(i).nabiz : g.kayit(i).spo2;
    if (v > enCok) enCok = v;
  }
  const bool azaldi = nabiz ? son * 5 <= enCok * 4 : enCok - son >= 4;
  return azaldi ? Kesilme::Azalarak : Kesilme::Aniden;
}

// v: değer; -1 = şu an gelmiyor.
void izle(DegerIzi& iz, int v, const Gecmis& g, bool nabiz) {
  if (v > 0) {
    iz.son = v;
    iz.kesilme = Kesilme::Yok;
  } else if (iz.son > 0 && iz.kesilme == Kesilme::Yok) {
    iz.kesilme = nasilKesildi(g, iz.son, nabiz);
  }
}

// Nabızsız geçen süre: yalnız bilek ya da parmak cihazı takılıyken sayılır.
void nabizsizSay(Kazazede& k, uint32_t simdiMs) {
  const Bulgular& b = k.bulgular;
  if (b.nabizVar == Cevap::Evet || k.parmak.nabizVar(simdiMs) == Cevap::Evet) {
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
  if (!k.olculdu || k.ziyaretRengi != Renk::Kirmizi || !duzgun) {
    k.duzeliyor = false;
    return;
  }
  if (!k.duzeliyor) {
    k.duzeliyor = true;
    k.duzelmeBasMs = simdiMs;
  }
  if (farkMs(simdiMs, k.duzelmeBasMs) >= kDuzelmeMs) k.ziyaretRengi = Renk::Sari;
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
  b.nabizVar = k.bileklik.nabizVar(simdiMs);
  b.nabizHizi = k.bileklik.nabiz(simdiMs);
  const Cevap parmakta = k.parmak.nabizVar(simdiMs);
  if (b.nabizVar == Cevap::Hayir && parmakta == Cevap::Evet) {
    b.nabizVar = Cevap::Bilinmiyor;  // bilek cihazı kaymış
  }
  // Bilek cihazı yok; parmaktaki cihaz takılı ve daha önce bulduğu nabzı artık bulamıyor.
  if (b.nabizVar == Cevap::Bilinmiyor && !takili(k.bileklik.durum(simdiMs)) &&
      parmakta == Cevap::Hayir && k.oksijenIzi.son > 0) {
    b.nabizVar = Cevap::Hayir;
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
  return k.bulgular.nabizVar == Cevap::Bilinmiyor || !takili(bilekDurumu(k, simdiMs));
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
  izle(k.nabizIzi, k.bulgular.nabizHizi, k.gecmis, true);
  izle(k.oksijenIzi, k.bulgular.spo2, k.gecmis, false);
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

Ziyaret::Ziyaret(Kazazede& k, uint32_t simdiMs)
    : k_(k), ilk_(!k.olculdu), turSecildi_(k.turSecildi), basMs_(simdiMs), yas_(k.bulgular.yas) {
  ilerle(simdiMs);
}

void Ziyaret::tur(Yas y, uint32_t simdiMs) {
  if (ekran_ != Ekran::Tur) return;
  yas_ = y;
  turSecildi_ = true;
  // Hemen kayda: ziyaret sürerken merkezin ekranı da doğru yaşın sınırlarını kullansın.
  k_.bulgular.yas = y;
  k_.turSecildi = true;
  yasSoruluyor_ = false;
  ilerle(simdiMs);
}

void Ziyaret::yasSor() {
  if (ekran_ == Ekran::Bitti) return;
  yasSoruluyor_ = true;
  ekran_ = Ekran::Tur;
}

void Ziyaret::atla(uint32_t simdiMs) {
  if (ekran_ == Ekran::Bitti) return;
  bitir(simdiMs, true);
}

void Ziyaret::guncelle(uint32_t simdiMs) { ilerle(simdiMs); }

Karar Ziyaret::karar(uint32_t simdiMs) const {
  if (ekran_ == Ekran::Bitti) return kazazedeKarari(k_, simdiMs);
  return beklerkenKarar(anlikBulgular(k_, simdiMs));
}

bool Ziyaret::sensorlerTakildi(uint32_t simdiMs) const {
  return k_.bileklik.durum(simdiMs) != SensorDurumu::BagliDegil &&
         k_.parmak.durum(simdiMs) != SensorDurumu::BagliDegil;
}

void Ziyaret::ilerle(uint32_t simdiMs) {
  if (ekran_ == Ekran::Bitti) return;
  if (!turSecildi_ || yasSoruluyor_) {
    ekran_ = Ekran::Tur;
    return;
  }

  const Bulgular b = anlikBulgular(k_, simdiMs);
  const Renk renk = triyaj(b).renk;
  if (ilk_ && renk == Renk::Kirmizi) {  // etiketle ve geç
    bitir(simdiMs);
    return;
  }

  // Bir değer geldi, öteki gelmedi: kTekDegerMs beklenir, sonra "ölçülemedi" sayılır.
  if (renk == Renk::Belirsiz || !degerEksik(b)) {
    tekDeger_ = false;
  } else if (!tekDeger_) {
    tekDeger_ = true;
    tekDegerMs_ = simdiMs;
  }
  const bool bekle = tekDeger_ && farkMs(simdiMs, tekDegerMs_) < kTekDegerMs;
  const bool sureDoldu = ilk_ || farkMs(simdiMs, basMs_) >= kTekrarEnAzMs;
  if (renk != Renk::Belirsiz && !bekle && sureDoldu) {
    bitir(simdiMs);
    return;
  }
  ekran_ = sensorlerTakildi(simdiMs) ? Ekran::Olcuyor : Ekran::SensorTak;
}

void Ziyaret::bitir(uint32_t simdiMs, bool yarida) {
  if (turSecildi_) {
    k_.turSecildi = true;
    k_.bulgular.yas = yas_;
  }
  k_.olculdu = true;
  k_.sonZiyaretMs = simdiMs;
  k_.bulgular = anlikBulgular(k_, simdiMs);

  // Personel kazazedeyi bu hâlde gördü; sıradaki çağrılar buna göre.
  k_.ziyaretRengi = kazazedeKarari(k_, simdiMs).renk;
  if (farkMs(simdiMs, k_.kotuRenkMs) <= kKotuRenkMs && k_.ziyaretRengi != Renk::Belirsiz &&
      dahaKotu(k_.kotuRenk, k_.ziyaretRengi)) {
    k_.ziyaretRengi = k_.kotuRenk;
  }
  k_.ziyaretteNabizYok = k_.bulgular.nabizVar == Cevap::Hayir;
  k_.nabizVardi = k_.bulgular.nabizVar == Cevap::Evet;
  const bool goruldu = !yarida && k_.ziyaretRengi != Renk::Belirsiz;
  k_.bilekSorunuGoruldu = goruldu && bilekOlcmuyor(k_, simdiMs);
  k_.parmakSorunuGoruldu = goruldu && parmakOlcmuyor(k_, simdiMs);
  k_.duzeliyor = false;
  ekran_ = Ekran::Bitti;
}
