// Sıradaki kazazede. Kurallar sira.h dosyasının başında.

#include "sira.h"

namespace {

int32_t aralik(const Karar& k, const SiraAyarlari& a) {
  switch (k.renk) {
    case Renk::Kirmizi: return a.kirmiziMs;
    case Renk::Belirsiz: return a.belirsizMs;
    default: break;
  }
  if (k.kritikUyari != Adim::Hicbiri) return a.kritikMs;  // kırmızıya yakın
  if (k.renk == Renk::Sari) return a.sariMs;
  return a.yesilMs;
}

bool sensorSorunu(const Kazazede& k, uint32_t simdiMs) {
  const SensorDurumu m = k.maske.durum(simdiMs);
  return !yerinde(k.bileklik.durum(simdiMs)) || !yerinde(k.solunum.durum(simdiMs)) ||
         m == SensorDurumu::TemasYok || m == SensorDurumu::Kayip;
}

// a, b'den önce mi gelir?
bool once(const SiraOgesi& a, const SiraOgesi& b) {
  if (a.sebep != b.sebep) return a.sebep < b.sebep;
  if (a.renk != b.renk) return renkSirasi(a.renk) < renkSirasi(b.renk);
  if (a.gecikmeMs != b.gecikmeMs) return a.gecikmeMs > b.gecikmeMs;
  return a.kazazede < b.kazazede;
}

}  // namespace

int renkSirasi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return 0;
    case Renk::Belirsiz: return 1;
    case Renk::Sari: return 2;
    default: return 3;
  }
}

bool yerinde(SensorDurumu d) {
  return d == SensorDurumu::Okuyor || d == SensorDurumu::Gecerli || d == SensorDurumu::Kararsiz;
}

bool kullanimda(const Kazazede& k, uint32_t simdiMs) {
  return k.olculdu || yerinde(k.bileklik.durum(simdiMs)) || yerinde(k.solunum.durum(simdiMs)) ||
         yerinde(k.maske.durum(simdiMs));
}

bool kotulesti(Renk simdi, Renk onceki) {
  if (simdi == Renk::Kirmizi) return onceki != Renk::Kirmizi;
  return simdi == Renk::Sari && onceki == Renk::Yesil;
}

int siraHazirla(const Kazazede kazazedeler[], int adet, bool bakilmamisVar, uint32_t simdiMs,
                SiraOgesi sira[], const SiraAyarlari& ayar) {
  int n = 0;
  bool bosBileklik = false;
  for (int i = 0; i < adet; ++i) {
    const Kazazede& k = kazazedeler[i];
    if (!kullanimda(k, simdiMs)) {
      bosBileklik = true;
      continue;
    }
    const Karar karar = kazazedeKarari(k, simdiMs);
    SiraOgesi o;
    o.kazazede = i;
    o.renk = karar.renk;
    if (!k.olculdu) {
      o.sebep = Sebep::IlkBakis;
    } else if (kotulesti(karar.renk, k.ziyaretRengi)) {
      o.sebep = Sebep::Kotulesti;
    } else if (karar.kritikUyari != Adim::Hicbiri && karar.kritikUyari != k.ziyaretUyarisi) {
      o.sebep = Sebep::KritikDeger;
    } else if (sensorSorunu(k, simdiMs)) {
      o.sebep = Sebep::Sensor;
    } else {
      const int32_t gecikme = farkMs(simdiMs, k.sonZiyaretMs) - aralik(karar, ayar);
      if (gecikme < 0) continue;  // bilinç zamanı gelmedi
      o.sebep = Sebep::Bilinc;
      o.gecikmeMs = gecikme;
    }
    sira[n++] = o;
  }
  if (bakilmamisVar && bosBileklik) {
    SiraOgesi o;
    o.sebep = Sebep::YeniKazazede;
    sira[n++] = o;
  }

  // Öğe az (en çok kitteki kazazede sayısı + 1): eldeki kartları sıralar gibi, her öğe
  // kendinden sonra gelenleri bir sağa kaydırarak yerine konur.
  for (int i = 1; i < n; ++i) {
    const SiraOgesi o = sira[i];
    int j = i;
    while (j > 0 && once(o, sira[j - 1])) {
      sira[j] = sira[j - 1];
      --j;
    }
    sira[j] = o;
  }
  return n;
}

int32_t kalanSureMs(const Kazazede kazazedeler[], int adet, uint32_t simdiMs,
                    const SiraAyarlari& ayar) {
  int32_t en = -1;
  for (int i = 0; i < adet; ++i) {
    const Kazazede& k = kazazedeler[i];
    if (!k.olculdu) continue;
    int32_t kalan = aralik(kazazedeKarari(k, simdiMs), ayar) - farkMs(simdiMs, k.sonZiyaretMs);
    if (kalan < 0) kalan = 0;
    if (en < 0 || kalan < en) en = kalan;
  }
  return en;
}
