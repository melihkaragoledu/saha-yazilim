// Sıradaki kazazede. Kurallar sira.h dosyasının başında.

#include "sira.h"

namespace {

// Son ziyaret biterken ya da sonra nabız vardı, şimdi yok.
bool nabizDurdu(const Kazazede& k, const Bulgular& b) {
  return k.nabizVardi && b.nabizVar == Cevap::Hayir;
}

// Son ziyaret biterken nabız yoktu, şimdi var.
bool nabizGeriGeldi(const Kazazede& k, const Bulgular& b) {
  return k.ziyaretteNabizYok && b.nabizVar == Cevap::Evet;
}

bool sensorSorunu(const Kazazede& k, Renk renk, uint32_t simdiMs) {
  const bool sureDoldu = farkMs(simdiMs, k.sonZiyaretMs) >= kBelirsizMs;
  if (renk == Renk::Belirsiz && sureDoldu) return true;
  if (bilekOlcmuyor(k, simdiMs) && !k.bilekSorunuGoruldu) {
    if (!yerinde(bilekDurumu(k, simdiMs)) || sureDoldu) return true;
  }
  if (parmakOlcmuyor(k, simdiMs) && !k.parmakSorunuGoruldu) {
    if (!yerinde(k.parmak.durum(simdiMs)) || sureDoldu) return true;
  }
  return false;
}

// Bilinen değerler normal; renk yalnız öteki ölçülemediği için sarı.
bool eksiktenSari(const Bulgular& b) {
  const DegerDurumlari d = degerDurumlari(b);
  return triyaj(b).renk == Renk::Sari && d.nabiz != Durum::Anormal && d.oksijen != Durum::Anormal;
}

// a, b'den önce mi gelir?
bool once(const SiraOgesi& a, const SiraOgesi& b) {
  if (a.sebep != b.sebep) return a.sebep < b.sebep;
  if (a.renk != b.renk) return renkSirasi(a.renk) < renkSirasi(b.renk);
  return a.kazazede < b.kazazede;
}

}  // namespace

int renkSirasi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return 0;
    case Renk::Belirsiz: return 1;
    case Renk::Sari: return 2;
    case Renk::Yesil: return 3;
    default: return 4;  // mor
  }
}

bool yerinde(SensorDurumu d) {
  return d == SensorDurumu::Okuyor || d == SensorDurumu::Gecerli || d == SensorDurumu::Kararsiz;
}

bool kullanimda(const Kazazede& k, uint32_t simdiMs) {
  return k.olculdu || k.turSecildi || yerinde(k.bileklik.durum(simdiMs)) || yerinde(k.parmak.durum(simdiMs));
}

bool kotulesti(Renk simdi, Renk onceki) {
  if (simdi == Renk::Kirmizi) return onceki != Renk::Kirmizi;
  return simdi == Renk::Sari && onceki == Renk::Yesil;
}

int siraHazirla(const Kazazede kazazedeler[], int adet, bool bakilmamisVar, uint32_t simdiMs,
                SiraOgesi sira[]) {
  int n = 0;
  bool bosBileklik = false;
  for (int i = 0; i < adet; ++i) {
    const Kazazede& k = kazazedeler[i];
    if (!kullanimda(k, simdiMs)) {
      bosBileklik = true;
      continue;
    }
    const Karar karar = kazazedeKarari(k, simdiMs);
    const Bulgular b = anlikBulgular(k, simdiMs);
    SiraOgesi o;
    o.kazazede = i;
    o.renk = karar.renk;
    if (!k.olculdu) {
      o.sebep = Sebep::IlkBakis;
    } else if (nabizDurdu(k, b)) {
      o.sebep = Sebep::NabizDurdu;
    } else if (kotulesti(karar.renk, k.ziyaretRengi) && !eksiktenSari(b)) {
      o.sebep = Sebep::Kotulesti;
    } else if (nabizGeriGeldi(k, b)) {
      o.sebep = Sebep::NabizDondu;
    } else if (sensorSorunu(k, karar.renk, simdiMs)) {
      o.sebep = Sebep::Sensor;
    } else {
      continue;  // gitmeye gerek yok, cihazlar izliyor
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

int bilgiSirasi(const Kazazede kazazedeler[], int adet, uint32_t simdiMs, int simdiki) {
  int secilen = -1;
  int enOnce = 0;
  for (int i = 0; i < adet; ++i) {
    const Kazazede& k = kazazedeler[i];
    if (!k.olculdu || k.bilgi.bitti) continue;
    const Renk renk = kazazedeKarari(k, simdiMs).renk;
    if (renk == Renk::Mor || anlikBulgular(k, simdiMs).nabizVar == Cevap::Hayir) continue;
    if (i == simdiki) return i;
    int yer = 10 * k.bilgi.ertelendi;  // küçük olan önce
    if (!cevapVar(k.bilgi)) yer += 1 + renkSirasi(renk);
    if (secilen >= 0 && yer >= enOnce) continue;
    secilen = i;
    enOnce = yer;
  }
  return secilen;
}
