#include "akis.h"

namespace {

// Sensör yerinde ve ölçüyor: son değerleri bu ana ait. (Yerinde değilken sensör son
// değerlerini tutar; onlar artık güncel değil.)
bool olcuyor(SensorDurumu s) {
  return s == SensorDurumu::Okuyor || s == SensorDurumu::Gecerli;
}

// Sensörlerin bilinen değerlerini b'ye yazar; sensör o an emin değilse b'deki değer kalır.
void sensorleriOku(const Kazazede& k, uint32_t simdiMs, Bulgular& b) {
  const Cevap nabiz = k.bileklik.nabizVar(simdiMs);
  if (nabiz != Cevap::Bilinmiyor) {
    b.nabizVar = nabiz;
    b.nabizHizi = k.bileklik.nabiz(simdiMs);
    b.spo2 = k.bileklik.spo2(simdiMs);  // nabız yoksa -1
  }
  const Cevap nefes = k.solunum.nefesAliyor();
  if (nefes != Cevap::Bilinmiyor) b.nefesAliyor = nefes;
  if (nefes == Cevap::Hayir) {
    b.solunumHizi = -1;  // nefes yoksa eski nefes hızı kalmamalı
    b.nefesDuzensiz = false;
  } else if (k.solunum.solunumHizi() >= 0) {
    b.solunumHizi = k.solunum.solunumHizi();
    b.nefesDuzensiz = k.solunum.duzensiz();
  }
}

// Sensörlerin bilinen değerlerini kayda yazar; "nefes yok" görüldüyse kalıcı işaretler.
void kaydaYaz(Kazazede& k, uint32_t simdiMs) {
  sensorleriOku(k, simdiMs, k.bulgular);
  if (k.bulgular.nefesAliyor == Cevap::Hayir) k.nefesYokGoruldu = true;
}

int ortalama(long toplam, int adet) { return static_cast<int>((toplam + adet / 2) / adet); }

// Nefes yok, nefesi durmuştu ya da nabız yok: bunlar renk titremesi önleminde beklemez.
bool acilMi(const Bulgular& b) {
  return b.nefesAliyor == Cevap::Hayir || b.nefesDurdu || b.nabizVar == Cevap::Hayir;
}

void renkFiltrele(Kazazede& k, uint32_t simdiMs) {
  RenkFiltresi& f = k.renkFiltresi;
  if (!k.olculdu) {  // renk ilk ziyarette verilir
    f.var = false;
    return;
  }
  const Bulgular b = anlikBulgular(k, simdiMs);
  const Karar ham = triyaj(b);
  // Kabul edilmiş renk yok (merkez yeniden açıldı): belirsiz kabul edilmez, sensörlerden
  // gelen ilk bilinen renk beklemeden kabul edilir.
  if (!f.var && ham.renk == Renk::Belirsiz) return;
  if (!f.var || acilMi(b) || ham.renk == f.kabul.renk) {
    f.var = true;
    f.kabul = ham;
    f.degerler = degerDurumlari(b);
    f.farkli = false;
    return;
  }
  if (!f.farkli) {
    f.farkli = true;
    f.farkBasMs = simdiMs;
  }
  if (farkMs(simdiMs, f.farkBasMs) >= kRenkBeklemeMs) {
    f.kabul = ham;
    f.degerler = degerDurumlari(b);
    f.farkli = false;
  }
}

// Yeni dakika: toplamlar sıfırlanır.
void dakikaBaslat(DakikaToplami& d, uint32_t basMs) {
  d.basMs = basMs;
  d.nabizToplam = 0;
  d.nabizAdet = 0;
  d.spo2Toplam = 0;
  d.spo2Adet = 0;
  d.nabizYok = false;
  d.nefesYok = false;
}

// Dakikalar sensörlerden biri ilk okumayı gönderince başlar. Döner: dakikalar sayılıyor mu.
bool dakikalarBasladi(Kazazede& k, uint32_t simdiMs) {
  DakikaToplami& d = k.dakika;
  if (d.basladi) return true;
  if (k.bileklik.durum(simdiMs) == SensorDurumu::BagliDegil &&
      k.solunum.durum(simdiMs) == SensorDurumu::BagliDegil) {
    return false;
  }
  d.basladi = true;
  d.basMs = simdiMs;
  d.solunumDakikasi = k.solunum.dakikaSayisi();
  return true;
}

// Biten dakikanın toplamlarından kaydı: ortalamalar ve işaretler. Nefes ve renk ayrıca.
DakikaKaydi toplamlardanKayit(const DakikaToplami& d) {
  DakikaKaydi r;
  r.bitisMs = d.basMs + static_cast<uint32_t>(kDakikaMs);
  if (d.nabizAdet > 0) r.nabiz = ortalama(d.nabizToplam, d.nabizAdet);
  if (d.spo2Adet > 0) r.spo2 = ortalama(d.spo2Toplam, d.spo2Adet);
  r.nabizYok = d.nabizYok;
  r.nefesYok = d.nefesYok;
  return r;
}

// Biten dakikalar kayda girer. Çağrılar bir süre kesildiyse birden çok dakika biter.
void bitenDakikalariKaydet(Kazazede& k, uint32_t simdiMs) {
  DakikaToplami& d = k.dakika;
  while (farkMs(simdiMs, d.basMs) >= kDakikaMs) {
    DakikaKaydi r = toplamlardanKayit(d);
    // Solunum sensörünün dakikası ve renk yalnız şu an biten dakikaya yazılır; çağrılar
    // kesildiyse aradaki dakikalarda bilinmiyor kalır.
    if (farkMs(simdiMs, r.bitisMs) < kDakikaMs) {
      if (k.solunum.dakikaSayisi() != d.solunumDakikasi) {
        r.nefes = k.solunum.sonDakika().nefes;
        r.nefesYok = r.nefesYok || k.solunum.sonDakika().nefesYok;
        d.solunumDakikasi = k.solunum.dakikaSayisi();
        // "Nefes yok" saniyelik güncellemelerin arasında kalıp kaçtıysa da kalıcı olur.
        if (k.solunum.sonDakika().nefesYok) k.nefesYokGoruldu = true;
      }
      r.renk = kazazedeKarari(k, simdiMs).renk;
    }
    k.gecmis.ekle(r);
    dakikaBaslat(d, r.bitisMs);
  }
}

// Bu anın değerleri sürmekte olan dakikaya eklenir.
void anlikDegerleriEkle(Kazazede& k, uint32_t simdiMs) {
  DakikaToplami& d = k.dakika;
  const Cevap nabiz = k.bileklik.nabizVar(simdiMs);
  if (nabiz == Cevap::Evet) {
    d.nabizToplam += k.bileklik.nabiz(simdiMs);
    ++d.nabizAdet;
  } else if (nabiz == Cevap::Hayir) {
    d.nabizYok = true;
  }
  const int spo2 = k.bileklik.spo2(simdiMs);
  if (spo2 >= 0) {
    d.spo2Toplam += spo2;
    ++d.spo2Adet;
  }
  if (olcuyor(k.solunum.durum(simdiMs)) && k.solunum.nefesAliyor() == Cevap::Hayir) {
    d.nefesYok = true;
  }
}

void dakikaIsle(Kazazede& k, uint32_t simdiMs) {
  if (!dakikalarBasladi(k, simdiMs)) return;
  bitenDakikalariKaydet(k, simdiMs);
  anlikDegerleriEkle(k, simdiMs);
}

// Kazazede nefes alıyor mu? Kanül daha karar vermediyse sezdiği tek nefes de yeter: karar
// çıkmadan nefes durursa da personel çağrılsın (nefesVardi).
bool nefesGorundu(const Kazazede& k) {
  if (k.bulgular.nefesAliyor == Cevap::Bilinmiyor) return k.solunum.nefesSezildi();
  return k.bulgular.nefesAliyor == Cevap::Evet;
}

}  // namespace

// Kayıttaki değerler ve sensörlerin şu anki değerleri (renk bekletilmeden).
Bulgular anlikBulgular(const Kazazede& k, uint32_t simdiMs) {
  Bulgular b = k.bulgular;
  sensorleriOku(k, simdiMs, b);
  b.nefesDurdu = k.nefesYokGoruldu;
  return b;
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
  kaydaYaz(k, simdiMs);
  if (nefesGorundu(k)) k.nefesVardi = true;
  if (k.bulgular.nabizVar == Cevap::Evet) k.nabizVardi = true;
  renkFiltrele(k, simdiMs);  // dakika kaydına bekletilmiş renk girer
  // Nefesi de nabzı da hiç görülmedi, mor oldu: personel onu zaten böyle gördü (akis.h).
  if (k.olculdu && !k.nefesVardi && !k.nabizVardi &&
      kazazedeKarari(k, simdiMs).renk == Renk::Mor) {
    k.ziyaretRengi = Renk::Mor;
  }
  // Personel kırmızı görmüştü, sonra düzeldi: yeniden kırmızı olursa personel yine çağrılsın.
  // Sarı yazılır: sarıda kalırsa çağrılmaz, personel daha kötüsünü görmüştü.
  const Renk renk = kazazedeKarari(k, simdiMs).renk;
  if (k.olculdu && k.ziyaretRengi == Renk::Kirmizi && (renk == Renk::Sari || renk == Renk::Yesil)) {
    k.ziyaretRengi = Renk::Sari;
  }
  dakikaIsle(k, simdiMs);
}

Karar kazazedeKarari(const Kazazede& k, uint32_t simdiMs) {
  const Bulgular b = anlikBulgular(k, simdiMs);
  const Karar ham = triyaj(b);
  const RenkFiltresi& f = k.renkFiltresi;
  if (!f.var || acilMi(b) || ham.renk == f.kabul.renk) return ham;
  return f.kabul;
}

DegerDurumlari kazazedeDegerleri(const Kazazede& k, uint32_t simdiMs) {
  const Bulgular b = anlikBulgular(k, simdiMs);
  const RenkFiltresi& f = k.renkFiltresi;
  // kazazedeKarari ile aynı koşul: renk beklemiyorsa değerlerin durumu da beklemez.
  if (!f.var || acilMi(b) || triyaj(b).renk == f.kabul.renk) return degerDurumlari(b);
  return f.degerler;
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
  bitir(simdiMs);
}

void Ziyaret::guncelle(uint32_t simdiMs) { ilerle(simdiMs); }

Karar Ziyaret::karar(uint32_t simdiMs) const {
  if (ekran_ == Ekran::Bitti) return kazazedeKarari(k_, simdiMs);
  return triyaj(anlik(simdiMs));
}

Bulgular Ziyaret::anlik(uint32_t simdiMs) const {
  // Yalnız sensörlerin o anki değerleri: önceki ziyaretin değerleri kullanılmaz.
  Bulgular b;
  b.yas = yas_;
  b.nabizVar = k_.bileklik.nabizVar(simdiMs);
  b.nabizHizi = k_.bileklik.nabiz(simdiMs);
  b.spo2 = k_.bileklik.spo2(simdiMs);
  if (olcuyor(k_.solunum.durum(simdiMs))) {
    b.nefesAliyor = k_.solunum.nefesAliyor();
    b.solunumHizi = k_.solunum.solunumHizi();
    b.nefesDuzensiz = k_.solunum.duzensiz();
  }
  b.nefesDurdu = k_.nefesYokGoruldu;
  return b;
}

bool Ziyaret::sensorlerTakildi(uint32_t simdiMs) const {
  return k_.bileklik.durum(simdiMs) != SensorDurumu::BagliDegil &&
         k_.solunum.durum(simdiMs) != SensorDurumu::BagliDegil;
}

void Ziyaret::ilerle(uint32_t simdiMs) {
  if (ekran_ == Ekran::Bitti) return;
  kaydaYaz(k_, simdiMs);  // "nefes yok" görüldüyse hemen kayda

  if (!turSecildi_ || yasSoruluyor_) {
    ekran_ = Ekran::Tur;
    return;
  }

  const Renk renk = triyaj(anlik(simdiMs)).renk;
  if (ilk_ && renk == Renk::Kirmizi) {  // etiketle ve geç
    bitir(simdiMs);
    return;
  }
  if (!sensorlerTakildi(simdiMs)) {
    ekran_ = Ekran::SensorTak;
    return;
  }

  const bool sureDoldu = ilk_ || farkMs(simdiMs, basMs_) >= kTekrarEnAzMs;
  if (renk != Renk::Belirsiz && sureDoldu) {
    bitir(simdiMs);
    return;
  }
  ekran_ = Ekran::Olcuyor;
}

void Ziyaret::bitir(uint32_t simdiMs) {
  kaydaYaz(k_, simdiMs);  // sensörlerin son değerleri (dakikaları çanta işler)
  Bulgular& b = k_.bulgular;
  if (turSecildi_) {
    k_.turSecildi = true;
    b.yas = yas_;
  }

  // Personel kazazedeyi bu renkle gördü; sıradaki kötüleşme buna göre. Renk
  // beklemez: renk titremesi önlemi bu renkten baştan başlar.
  k_.renkFiltresi.var = false;
  const Karar karar = kazazedeKarari(k_, simdiMs);
  k_.ziyaretRengi = karar.renk;
  k_.renkFiltresi.degerler = kazazedeDegerleri(k_, simdiMs);
  k_.renkFiltresi.var = true;
  k_.renkFiltresi.kabul = karar;
  k_.renkFiltresi.farkli = false;

  k_.ziyaretteNefesYok = b.nefesAliyor == Cevap::Hayir;
  k_.nefesVardi = nefesGorundu(k_);
  k_.nabizVardi = b.nabizVar == Cevap::Evet;
  k_.olculdu = true;
  k_.sonZiyaretMs = simdiMs;
  ekran_ = Ekran::Bitti;
}
