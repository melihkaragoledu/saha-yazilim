// Sanal kazazede ve sensörleri. Açıklama sanal.h dosyasının başında.

#include "sanal.h"

namespace {

// a'dan b'ye, sure'nin gecen kadarı.
int ara(int a, int b, int32_t gecen, int32_t sure) {
  return a + static_cast<int>(static_cast<int64_t>(b - a) * gecen / sure);
}

// Cihazın o anki okuması.
BileklikOkuma okuma(const Fizyoloji& f, uint32_t t, bool temas, bool kipirdiyor, Rastgele& r) {
  BileklikOkuma o;
  o.zamanMs = t;
  o.temas = temas;
  if (!temas) return o;  // deriye değmiyor: değer yok
  if (kipirdiyor) {
    o.kipirdama = true;
    o.kalite = r.aralik(10, 40);
    o.nabiz = r.aralik(40, 180);
    o.spo2 = r.aralik(80, 100);
    return o;
  }
  o.kalite = r.aralik(80, 95);
  if (f.nabiz > 0) {
    o.nabiz = f.nabiz + r.aralik(-2, 2);
    if (o.nabiz < 1) o.nabiz = 1;
    o.spo2 = f.spo2 + r.aralik(-1, 1);
    if (o.spo2 > 100) o.spo2 = 100;
  }
  return o;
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
    if (gecen > 0) {  // değişim sürüyor: sayılar kayar
      const int32_t sure = farkMs(d.bitisMs, d.basMs);
      f.nabiz = ara(f.nabiz, d.hedef.nabiz, gecen, sure);
      f.spo2 = ara(f.spo2, d.hedef.spo2, gecen, sure);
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

void SanalSensorler::cihazlariTak(const SanalKazazede& s) {
  bilek_ = Hal::Takili;
  if (!s.parmakYarali) parmak_ = Hal::Takili;
}

bool SanalSensorler::sorunVar() const {
  return bilek_ == Hal::Cikti || parmak_ == Hal::Cikti || parmak_ == Hal::PilBitti;
}

void SanalSensorler::duzelt() {
  if (bilek_ == Hal::Cikti) bilek_ = Hal::Takili;
  if (parmak_ == Hal::Cikti || parmak_ == Hal::PilBitti) parmak_ = Hal::Takili;
}

void SanalSensorler::saniye(const SanalKazazede& s, uint32_t t, Rastgele& r, Canta& canta,
                            int kazazede) {
  // Zamanı gelen arızalar. Takılı olmayan sensöre olan arıza etkisiz kalır.
  while (arizaSirasi_ < s.arizaSayisi && farkMs(t, s.ariza[arizaSirasi_].zamanMs) >= 0) {
    const ArizaOlayi& a = s.ariza[arizaSirasi_++];
    switch (a.tur) {
      case Ariza::BilekCikti:
        if (bilek_ == Hal::Takili) bilek_ = Hal::Cikti;
        break;
      case Ariza::ParmakCikti:
        if (parmak_ == Hal::Takili) parmak_ = Hal::Cikti;
        break;
      case Ariza::ParmakPilBitti:
        if (parmak_ == Hal::Takili) parmak_ = Hal::PilBitti;
        break;
      case Ariza::Kipirdama:
        kipirdiyor_ = true;
        kipirdamaBitisMs_ = a.zamanMs + static_cast<uint32_t>(a.sureMs);
        break;
    }
  }
  if (kipirdiyor_ && farkMs(t, kipirdamaBitisMs_) >= 0) kipirdiyor_ = false;
  const Fizyoloji f = s.durum(t);

  // Her cihaz saniyede bir okuma gönderir; pili biten göndermez.
  uint8_t m[kMesajEnFazlaBayt];
  if (bilek_ != Hal::Takilmadi) {
    const BileklikOkuma o = okuma(f, t, bilek_ == Hal::Takili, kipirdiyor_, r);
    canta.mesajAl(m, bileklikMesaji(canta.kitNo(), kazazede, o, m), t);
  }
  if (parmak_ == Hal::Takili || parmak_ == Hal::Cikti) {
    const BileklikOkuma o = okuma(f, t, parmak_ == Hal::Takili, kipirdiyor_, r);
    canta.mesajAl(m, parmakMesaji(canta.kitNo(), kazazede, o, m), t);
  }
}
