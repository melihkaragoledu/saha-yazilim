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
  }
  const Cevap nefes = k.solunum.nefesAliyor();
  if (nefes != Cevap::Bilinmiyor) b.nefesAliyor = nefes;
  if (nefes == Cevap::Hayir) {
    b.solunumHizi = -1;  // nefes yoksa eski nefes hızı kalmamalı
  } else if (k.solunum.solunumHizi() >= 0) {
    b.solunumHizi = k.solunum.solunumHizi();
  }
}

// Sensörlerin bilinen değerlerini kayda yazar; "nefes yok" görüldüyse kalıcı işaretler.
void kaydaYaz(Kazazede& k, uint32_t simdiMs) {
  sensorleriOku(k, simdiMs, k.bulgular);
  if (k.bulgular.nefesAliyor == Cevap::Hayir) k.nefesYokGoruldu = true;
}

int ortalama(long toplam, int adet) { return static_cast<int>((toplam + adet / 2) / adet); }

// Kayıttaki değerler ve sensörlerin şu anki değerleri (renk bekletilmeden).
Bulgular anlikBulgular(const Kazazede& k, uint32_t simdiMs) {
  Bulgular b = k.bulgular;
  sensorleriOku(k, simdiMs, b);
  if (k.nefesYokGoruldu) b.nefesAliyor = Cevap::Hayir;
  return b;
}

// Nefes yok ya da nabız yok: bunlar renk titremesi önleminde beklemez.
bool acilMi(const Bulgular& b) {
  return b.nefesAliyor == Cevap::Hayir || b.nabizVar == Cevap::Hayir;
}

// Sıra ve kayıt için önemli olan: renk ve kritik değer uyarısı.
bool ayniKarar(const Karar& a, const Karar& b) {
  return a.renk == b.renk && a.kritikUyari == b.kritikUyari;
}

void renkFiltrele(Kazazede& k, uint32_t simdiMs) {
  RenkFiltresi& f = k.renkFiltresi;
  if (!k.olculdu) {  // renk ilk ziyarette verilir
    f.var = false;
    return;
  }
  const Bulgular b = anlikBulgular(k, simdiMs);
  const Karar ham = triyaj(b);
  if (!f.var || acilMi(b) || ayniKarar(ham, f.kabul)) {
    f.var = true;
    f.kabul = ham;
    f.farkli = false;
    return;
  }
  if (!f.farkli) {
    f.farkli = true;
    f.farkBasMs = simdiMs;
  }
  if (farkMs(simdiMs, f.farkBasMs) >= kRenkBeklemeMs) {
    f.kabul = ham;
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
  d.gozOlcum = 0;
  d.gozHareket = 0;
  d.sicaklikToplam = 0;
  d.sicaklikAdet = 0;
}

// Dakikalar sensörlerden biri ilk okumayı gönderince başlar. Döner: dakikalar sayılıyor mu.
bool dakikalarBasladi(Kazazede& k, uint32_t simdiMs) {
  DakikaToplami& d = k.dakika;
  if (d.basladi) return true;
  if (k.bileklik.durum(simdiMs) == SensorDurumu::BagliDegil &&
      k.solunum.durum(simdiMs) == SensorDurumu::BagliDegil &&
      k.maske.durum(simdiMs) == SensorDurumu::BagliDegil) {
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
  r.gozOlcum = d.gozOlcum;
  r.gozHareket = d.gozHareket;
  if (d.sicaklikAdet > 0) r.sicaklik = ortalama(d.sicaklikToplam, d.sicaklikAdet);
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
    } else {
      // Kesinti sırasında biten göz ölçümlerinin hangi dakikaya ait olduğu bilinmiyor.
      d.gozOlcumGorulen = k.maske.olcumSayisi();
      d.gozHareketGorulen = k.maske.hareketSayisi();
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
  // Son çağrıdan beri biten göz ölçümleri.
  d.gozOlcum += k.maske.olcumSayisi() - d.gozOlcumGorulen;
  d.gozHareket += k.maske.hareketSayisi() - d.gozHareketGorulen;
  d.gozOlcumGorulen = k.maske.olcumSayisi();
  d.gozHareketGorulen = k.maske.hareketSayisi();
  const int sicaklik = k.maske.sicaklik(simdiMs);
  if (sicaklik >= 0) {
    d.sicaklikToplam += sicaklik;
    ++d.sicaklikAdet;
  }
}

void dakikaIsle(Kazazede& k, uint32_t simdiMs) {
  if (!dakikalarBasladi(k, simdiMs)) return;
  bitenDakikalariKaydet(k, simdiMs);
  anlikDegerleriEkle(k, simdiMs);
}

}  // namespace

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
  renkFiltrele(k, simdiMs);  // dakika kaydına bekletilmiş renk girer
  dakikaIsle(k, simdiMs);
}

Karar kazazedeKarari(const Kazazede& k, uint32_t simdiMs) {
  const Bulgular b = anlikBulgular(k, simdiMs);
  const Karar ham = triyaj(b);
  const RenkFiltresi& f = k.renkFiltresi;
  if (!f.var || acilMi(b) || ayniKarar(ham, f.kabul)) return ham;
  return f.kabul;
}

Ziyaret::Ziyaret(Kazazede& k, uint32_t simdiMs)
    : k_(k), ilk_(!k.olculdu), turSecildi_(k.turSecildi) {
  // Bilinç her ziyarette yeniden sorulur (yeni_'de bilinmiyor). Yaş grubu sorulmaz.
  yeni_.yas = k.bulgular.yas;
  ilerle(simdiMs);
}

void Ziyaret::tur(Yas y, uint32_t simdiMs) {
  if (ekran_ != Ekran::Tur) return;
  yeni_.yas = y;
  turSecildi_ = true;
  ilerle(simdiMs);
}

void Ziyaret::cevap(bool evet, uint32_t simdiMs) {
  switch (ekran_) {
    case Ekran::Komuta:
      if (evet) {
        yeni_.komutaUyuyor = Cevap::Evet;
      } else {
        yeni_.komutaUyuyor = Cevap::Hayir;
      }
      break;
    case Ekran::AvpuGoz:
      if (evet) {
        yeni_.avpu = Avpu::Uyanik;
      } else {
        avpuAdim_ = Ekran::AvpuSes;
      }
      break;
    case Ekran::AvpuSes:
      if (evet) {
        yeni_.avpu = Avpu::Sese;
      } else {
        avpuAdim_ = Ekran::AvpuAgri;
      }
      break;
    case Ekran::AvpuAgri:
      // "Hayır" uygunsuz tepkiyi de hiç tepki olmamasını da kapsar; ikisi de kritik.
      if (evet) {
        yeni_.avpu = Avpu::AgriyaUygun;
      } else {
        yeni_.avpu = Avpu::AgriyaUygunsuz;
      }
      break;
    default:
      return;  // bu ekranda evet/hayır sorusu yok
  }
  ilerle(simdiMs);
}

void Ziyaret::maskeYok(uint32_t simdiMs) {
  if (ekran_ != Ekran::MaskeTak) return;
  maskeYok_ = true;
  ilerle(simdiMs);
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
  Bulgular b = yeni_;
  b.nabizVar = k_.bileklik.nabizVar(simdiMs);
  b.nabizHizi = k_.bileklik.nabiz(simdiMs);
  if (olcuyor(k_.solunum.durum(simdiMs))) {
    b.nefesAliyor = k_.solunum.nefesAliyor();
    b.solunumHizi = k_.solunum.solunumHizi();
  }
  if (k_.nefesYokGoruldu) b.nefesAliyor = Cevap::Hayir;
  return b;
}

bool Ziyaret::sensorlerTakildi(uint32_t simdiMs) const {
  return k_.bileklik.durum(simdiMs) != SensorDurumu::BagliDegil &&
         k_.solunum.durum(simdiMs) != SensorDurumu::BagliDegil;
}

void Ziyaret::ilerle(uint32_t simdiMs) {
  if (ekran_ == Ekran::Bitti) return;
  kaydaYaz(k_, simdiMs);  // "nefes yok" görüldüyse hemen kayda

  if (!turSecildi_) {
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

  // Bilinç soruları.
  if (yeni_.yas == Yas::Yetiskin) {
    if (yeni_.komutaUyuyor == Cevap::Bilinmiyor) {
      ekran_ = Ekran::Komuta;
      return;
    }
  } else if (yeni_.avpu == Avpu::Bilinmiyor) {
    ekran_ = avpuAdim_;
    return;
  }

  // Göz maskesi gözleri kapattığı için bilinç sorularından sonra takılır.
  if (!maskeYok_ && !k_.maskeYok && k_.maske.durum(simdiMs) == SensorDurumu::BagliDegil) {
    ekran_ = Ekran::MaskeTak;
    return;
  }

  if (renk != Renk::Belirsiz) {
    bitir(simdiMs);
    return;
  }
  ekran_ = Ekran::Olcuyor;
}

void Ziyaret::bitir(uint32_t simdiMs) {
  kaydaYaz(k_, simdiMs);  // sensörlerin son değerleri (dakikaları çanta işler)
  // Bu ziyarette girilenler yazılır; girilemeyenlerde eski değer kalır.
  Bulgular& b = k_.bulgular;
  if (turSecildi_) {
    k_.turSecildi = true;
    b.yas = yeni_.yas;
  }
  if (yeni_.komutaUyuyor != Cevap::Bilinmiyor) b.komutaUyuyor = yeni_.komutaUyuyor;
  if (yeni_.avpu != Avpu::Bilinmiyor) b.avpu = yeni_.avpu;
  if (maskeYok_) k_.maskeYok = true;

  // Personel kazazedeyi bu renkle gördü; sıradaki kötüleşme buna göre. Bilinç cevabı
  // beklemez: renk titremesi önlemi baştan başlar.
  k_.renkFiltresi.var = false;
  const Karar karar = kazazedeKarari(k_, simdiMs);
  k_.ziyaretRengi = karar.renk;
  k_.ziyaretUyarisi = karar.kritikUyari;

  k_.olculdu = true;
  k_.sonZiyaretMs = simdiMs;
  ekran_ = Ekran::Bitti;
}
