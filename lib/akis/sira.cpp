// Sıradaki kazazede. Kurallar sira.h dosyasının başında.

#include "sira.h"

namespace {

// Göz yeniden ölçme aralığı. Morda göz zamanı yok; çağıran önce ona bakar.
int32_t aralik(Renk r, const SiraAyarlari& a) {
  switch (r) {
    case Renk::Kirmizi: return a.kirmiziMs;
    case Renk::Belirsiz: return a.belirsizMs;
    case Renk::Sari: return a.sariMs;
    default: return a.yesilMs;
  }
}

// Son ziyaret biterken ya da sonra nefes vardı, şimdi yok.
bool nefesDurdu(const Kazazede& k, uint32_t simdiMs) {
  if (!k.nefesVardi || !yerinde(k.solunum.durum(simdiMs))) return false;
  return k.solunum.nefesAliyor() == Cevap::Hayir;
}

// Son ziyaret biterken ya da sonra nabız vardı, şimdi yok.
bool nabizDurdu(const Kazazede& k, uint32_t simdiMs) {
  if (!k.nabizVardi || !yerinde(k.bileklik.durum(simdiMs))) return false;
  return k.bileklik.nabizVar(simdiMs) == Cevap::Hayir;
}

// Son ziyaret biterken nefes yoktu, şimdi nefes alıyor.
bool nefesGeriGeldi(const Kazazede& k, uint32_t simdiMs) {
  if (!k.ziyaretteNefesYok || !yerinde(k.solunum.durum(simdiMs))) return false;
  return k.solunum.nefesAliyor() == Cevap::Evet;
}

// Göz zamanı ne kadar geçti; eksi = daha gelmedi. Morda çağrılmaz.
int32_t gozGecikmesi(const Kazazede& k, Renk renk, uint32_t simdiMs, const SiraAyarlari& ayar) {
  if (k.gozHemen) return farkMs(simdiMs, k.sonZiyaretMs);  // merkez yeniden açıldı
  return farkMs(simdiMs, k.gozMs) - aralik(renk, ayar);
}

bool sensorSorunu(const Kazazede& k, Renk renk, uint32_t simdiMs, const SiraAyarlari& ayar) {
  if (!yerinde(k.bileklik.durum(simdiMs)) || !yerinde(k.solunum.durum(simdiMs))) return true;
  // Sensörler takılı ama biri uzun süredir ölçemiyor. Göz eksikse sebep 8'e kalır.
  return renk == Renk::Belirsiz && k.bulgular.gozTepkisi != GozTepkisi::Bilinmiyor &&
         farkMs(simdiMs, k.sonZiyaretMs) >= aralik(renk, ayar);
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
    case Renk::Yesil: return 3;
    default: return 4;  // mor
  }
}

bool yerinde(SensorDurumu d) {
  return d == SensorDurumu::Okuyor || d == SensorDurumu::Gecerli || d == SensorDurumu::Kararsiz;
}

bool kullanimda(const Kazazede& k, uint32_t simdiMs) {
  return k.olculdu || yerinde(k.bileklik.durum(simdiMs)) || yerinde(k.solunum.durum(simdiMs));
}

bool kotulesti(Renk simdi, Renk onceki) {
  if (simdi == Renk::Kirmizi) return onceki != Renk::Kirmizi;
  if (simdi == Renk::Mor) return onceki != Renk::Mor;
  return simdi == Renk::Sari && onceki == Renk::Yesil;
}

bool gozIstenmeli(const Kazazede& k, uint32_t simdiMs, const SiraAyarlari& ayar) {
  if (!k.olculdu) return false;  // ilk ziyarette ölçülür
  const Renk renk = kazazedeKarari(k, simdiMs).renk;
  if (k.gozAday != GozTepkisi::Bilinmiyor) return true;
  if (renk == Renk::Mor) return false;
  if (k.bulgular.gozTepkisi == GozTepkisi::Bilinmiyor) return true;
  if (gozGecikmesi(k, renk, simdiMs, ayar) >= 0) return true;
  const int32_t gecen = farkMs(simdiMs, k.gozMs);
  const bool kotu = nefesDurdu(k, simdiMs) || nabizDurdu(k, simdiMs) ||
                    kotulesti(renk, k.ziyaretRengi) || nefesGeriGeldi(k, simdiMs);
  return kotu && gecen >= kGozAcilMs;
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
    } else if ((karar.renk == Renk::Kirmizi || karar.renk == Renk::Mor) && nefesDurdu(k, simdiMs)) {
      o.sebep = Sebep::NefesDurdu;
    } else if ((karar.renk == Renk::Kirmizi || karar.renk == Renk::Mor) && nabizDurdu(k, simdiMs)) {
      o.sebep = Sebep::NabizDurdu;
    } else if (kotulesti(karar.renk, k.ziyaretRengi)) {
      o.sebep = Sebep::Kotulesti;
    } else if (nefesGeriGeldi(k, simdiMs)) {
      o.sebep = Sebep::NefesDondu;
    } else if (sensorSorunu(k, karar.renk, simdiMs, ayar)) {
      o.sebep = Sebep::Sensor;
    } else {
      if (karar.renk == Renk::Mor) continue;  // morda göz zamanı yok
      const int32_t gecikme = gozGecikmesi(k, karar.renk, simdiMs, ayar);
      // Göz zamanı gelmedi ya da modül ölçmeyi deniyor.
      if (gecikme < 0 || (!k.gozHemen && gecikme < kGozDenemeMs)) continue;
      o.sebep = Sebep::Goz;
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
    const Renk renk = kazazedeKarari(k, simdiMs).renk;
    if (renk == Renk::Mor) continue;  // morda göz zamanı yok
    int32_t kalan = -gozGecikmesi(k, renk, simdiMs, ayar);
    if (kalan < 0 || k.gozHemen) kalan = 0;
    if (en < 0 || kalan < en) en = kalan;
  }
  return en;
}
