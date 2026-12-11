// Sanal kazazede ve sensörleri. Açıklama sanal.h dosyasının başında.

#include "sanal.h"

namespace {

// a'dan b'ye, sure'nin gecen kadarı.
int ara(int a, int b, int32_t gecen, int32_t sure) {
  return a + static_cast<int>(static_cast<int64_t>(b - a) * gecen / sure);
}

// Okumayı mesaja çevirip çantaya gönderir; mesaj okumanın zamanında varır.
void gonder(Canta& c, int kazazede, const BileklikOkuma& o) {
  uint8_t m[kMesajEnFazlaBayt];
  c.mesajAl(m, bileklikMesaji(c.kitNo(), kazazede, o, m), o.zamanMs);
}

void gonder(Canta& c, int kazazede, const KanulOkuma& o) {
  uint8_t m[kMesajEnFazlaBayt];
  c.mesajAl(m, solunumMesaji(c.kitNo(), kazazede, o, m), o.zamanMs);
}

void gonder(Canta& c, int kazazede, const MaskeOkuma& o) {
  uint8_t m[kMesajEnFazlaBayt];
  c.mesajAl(m, maskeMesaji(c.kitNo(), kazazede, o, m), o.zamanMs);
}

}  // namespace

uint32_t Rastgele::sayi() {
  s_ ^= s_ << 13;
  s_ ^= s_ >> 17;
  s_ ^= s_ << 5;
  return s_;
}

int Rastgele::aralik(int alt, int ust) {
  return alt + static_cast<int>(sayi() % static_cast<uint32_t>(ust - alt + 1));
}

bool Rastgele::olasilik(int yuzde) { return aralik(1, 100) <= yuzde; }

Fizyoloji SanalKazazede::durum(uint32_t t) const {
  Fizyoloji f = bas;
  for (int i = 0; i < degisimSayisi; ++i) {
    const Degisim& d = degisim[i];
    if (farkMs(t, d.bitisMs) >= 0) {
      f = d.hedef;  // değişim bitti
      continue;
    }
    const int32_t gecen = farkMs(t, d.basMs);
    if (gecen > 0) {  // değişim sürüyor: sayılar kayar, göz tepkisi henüz değişmez
      const int32_t sure = farkMs(d.bitisMs, d.basMs);
      f.nefes = ara(f.nefes, d.hedef.nefes, gecen, sure);
      f.nabiz = ara(f.nabiz, d.hedef.nabiz, gecen, sure);
      f.spo2 = ara(f.spo2, d.hedef.spo2, gecen, sure);
      f.gozHareket = ara(f.gozHareket, d.hedef.gozHareket, gecen, sure);
      f.sicaklik = ara(f.sicaklik, d.hedef.sicaklik, gecen, sure);
    }
    break;  // sonraki değişimler henüz başlamadı
  }
  return f;
}

SanalKazazede& SanalKazazede::degis(uint32_t basMs, uint32_t bitisMs, const Fizyoloji& hedef) {
  if (degisimSayisi < kEnFazlaDegisim) degisim[degisimSayisi++] = {basMs, bitisMs, hedef};
  return *this;
}

SanalKazazede& SanalKazazede::arizaEkle(uint32_t zamanMs, Ariza tur, int32_t sureMs) {
  if (arizaSayisi < kEnFazlaAriza) ariza[arizaSayisi++] = {zamanMs, tur, sureMs};
  return *this;
}

void SanalSensorler::bileklikVeSolunumTak(uint32_t t) {
  bileklik_ = Hal::Takili;
  solunum_ = Hal::Takili;
  sonrakiNefesMs_ = t + 1000;
}

void SanalSensorler::maskeTak(uint32_t t) {
  maske_ = Hal::Takili;
  sonrakiGozMs_ = t + 5000;
}

bool SanalSensorler::sorunVar() const {
  return bileklik_ == Hal::Cikti || solunum_ == Hal::Cikti || solunum_ == Hal::PilBitti ||
         maske_ == Hal::Cikti;
}

void SanalSensorler::duzelt(uint32_t t) {
  if (bileklik_ == Hal::Cikti) bileklik_ = Hal::Takili;
  if (solunum_ == Hal::Cikti || solunum_ == Hal::PilBitti) {
    solunum_ = Hal::Takili;
    sonrakiNefesMs_ = t + 1000;
  }
  if (maske_ == Hal::Cikti) {
    maske_ = Hal::Takili;
    sonrakiGozMs_ = t + 5000;
  }
}

void SanalSensorler::saniye(const SanalKazazede& s, uint32_t t, Rastgele& r, Canta& canta,
                            int kazazede) {
  // Zamanı gelen arızalar. Takılı olmayan sensöre olan arıza etkisiz kalır.
  while (arizaSirasi_ < s.arizaSayisi && farkMs(t, s.ariza[arizaSirasi_].zamanMs) >= 0) {
    const ArizaOlayi& a = s.ariza[arizaSirasi_++];
    switch (a.tur) {
      case Ariza::BileklikCikti:
        if (bileklik_ == Hal::Takili) bileklik_ = Hal::Cikti;
        break;
      case Ariza::SolunumCikti:
        if (solunum_ == Hal::Takili) solunum_ = Hal::Cikti;
        break;
      case Ariza::MaskeCikti:
        if (maske_ == Hal::Takili) maske_ = Hal::Cikti;
        break;
      case Ariza::SolunumPilBitti:
        if (solunum_ == Hal::Takili) solunum_ = Hal::PilBitti;
        break;
      case Ariza::Kipirdama:
        kipirdiyor_ = true;
        kipirdamaBitisMs_ = a.zamanMs + static_cast<uint32_t>(a.sureMs);
        break;
    }
  }
  if (kipirdiyor_ && farkMs(t, kipirdamaBitisMs_) >= 0) kipirdiyor_ = false;
  const Fizyoloji f = s.durum(t);

  // Bileklik: saniyede bir okuma.
  if (bileklik_ != Hal::Takilmadi) {
    BileklikOkuma o;
    o.zamanMs = t;
    o.temas = bileklik_ == Hal::Takili;
    if (!o.temas) {
      // deriye değmiyor: değer yok
    } else if (kipirdiyor_) {
      o.kipirdama = true;
      o.kalite = r.aralik(10, 40);
      o.nabiz = r.aralik(40, 180);
      o.spo2 = r.aralik(80, 100);
    } else {
      o.kalite = r.aralik(80, 95);
      if (f.nabiz > 0) {
        o.nabiz = f.nabiz + r.aralik(-2, 2);
        o.spo2 = f.spo2 + r.aralik(-1, 1);
        if (o.spo2 > 100) o.spo2 = 100;
      }
    }
    gonder(canta, kazazede, o);
  }

  // Solunum sensörü: her nefeste bir okuma, saniyede bir durum okuması.
  if (solunum_ == Hal::Takili) {
    if (f.nefes > 0) {
      const int32_t aralikMs = 60000 / f.nefes;
      while (farkMs(t, sonrakiNefesMs_) >= 0) {
        gonder(canta, kazazede, KanulOkuma{sonrakiNefesMs_, true, true});
        const int32_t sapma = aralikMs / 20;  // %5 oynar
        sonrakiNefesMs_ += static_cast<uint32_t>(aralikMs + r.aralik(-sapma, sapma));
      }
    } else {
      sonrakiNefesMs_ = t + 1000;  // nefes yeniden başlarsa bir saniye sonra
    }
    gonder(canta, kazazede, KanulOkuma{t, true, false});
  } else if (solunum_ == Hal::Cikti) {
    gonder(canta, kazazede, KanulOkuma{t, false, false});
  }

  // Maske: saniyede bir okuma; 20 saniyede bir göz ölçümü biter.
  if (maske_ == Hal::Takili) {
    MaskeOkuma o;
    o.zamanMs = t;
    o.takili = true;
    o.sicaklik = f.sicaklik + r.aralik(-1, 1);
    if (farkMs(t, sonrakiGozMs_) >= 0) {
      o.goz = 0;
      if (r.olasilik(f.gozHareket)) o.goz = 1;
      sonrakiGozMs_ = t + 20000;
    }
    gonder(canta, kazazede, o);
  } else if (maske_ == Hal::Cikti) {
    gonder(canta, kazazede, MaskeOkuma{t, false, -1, -1});
  }
}
