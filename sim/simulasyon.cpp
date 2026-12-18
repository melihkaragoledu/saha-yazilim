// Simülasyon. Açıklama simulasyon.h dosyasının başında.

#include "simulasyon.h"

#include <cstdio>
#include <cstring>

namespace {

const char* sebepAdi(Sebep s) {
  switch (s) {
    case Sebep::NefesDurdu: return "nefesi durdu";
    case Sebep::NabizDurdu: return "nabzı durdu";
    case Sebep::Kotulesti: return "kötüleşti";
    case Sebep::NefesDondu: return "nefes döndü";
    case Sebep::IlkBakis: return "ilk bakış";
    case Sebep::YeniKazazede: return "yeni kazazede";
    case Sebep::Sensor: return "sensör";
    default: return "göz ölçülemedi";
  }
}

// Tür ekranında personelin basacağı düğme.
const char* yasDugmesi(Yas y) {
  switch (y) {
    case Yas::Cocuk: return "Çocuk";
    case Yas::Bebek: return "Bebek";
    default: return "Yetişkin";
  }
}

const char* renkAdi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return "KIRMIZI";
    case Renk::Sari: return "SARI";
    case Renk::Yesil: return "YEŞİL";
    case Renk::Mor: return "MOR";
    default: return "BELİRSİZ";
  }
}

}  // namespace

Simulasyon::Simulasyon(const SanalKazazede sahne[], int adet, const SimAyarlari& ayar)
    : ayar_(ayar), canta_(ayar.kitNo), kol_(ayar.kitNo), rastgele_(ayar.tohum) {
  adet_ = adet;
  if (adet_ < 0) adet_ = 0;
  if (adet_ > kSahneEnFazla) adet_ = kSahneEnFazla;
  for (int i = 0; i < adet_; ++i) {
    sahne_[i] = sahne[i];
    bileklik_[i] = -1;
  }
}

int Simulasyon::sahneOf(int bileklik) const {
  for (int i = 0; i < adet_; ++i) {
    if (bileklik_[i] == bileklik) return i;
  }
  return -1;
}

bool Simulasyon::bakilmamisVar() const {
  for (int i = 0; i < adet_; ++i) {
    if (bileklik_[i] < 0) return true;
  }
  return false;
}

void Simulasyon::olay(OlayTuru tur, uint32_t t, int bileklik, int sahne, Sebep sebep, Renk renk,
                      Renk onceki) {
  Olay o;
  o.zamanMs = t;
  o.tur = tur;
  o.bileklik = bileklik;
  o.sahne = sahne;
  o.sebep = sebep;
  o.renk = renk;
  o.onceki = onceki;
  olaylar_.push_back(o);
}

void Simulasyon::calistir() {
  while (!bitti_) saniye();
}

void Simulasyon::saniye() {
  if (bitti_) return;
  const uint32_t t = simdi_;
  if (farkMs(t, ayar_.attMs) >= 0) {
    olay(OlayTuru::AttGeldi, t, -1, -1);
    bitti_ = true;
    return;
  }

  // 1. Sensörler okuma mesajı gönderir.
  for (int i = 0; i < adet_; ++i) {
    if (bileklik_[i] >= 0) sensor_[i].saniye(sahne_[i], t, rastgele_, canta_, bileklik_[i]);
  }
  // 2. Çanta ünitesi kayıtları ve sürmekte olan ziyareti günceller; kol ünitesine ekran
  //    bilgisi gider. Kol ünitesi QR'ı yenilemek isterse çantaya yazar.
  canta_.saniye(t);
  kolaEkranGonder(t);
  uint8_t m[kMesajEnFazlaBayt];
  cantayaGonder(m, kol_.saniye(t, m), t);
  gozModulleri(t);
  // 3. Personel.
  personel(t);
  // 4. Renk değişimleri (ilk ziyareti bitmiş kazazedelerde).
  for (int b = 0; b < kKitBoyu; ++b) {
    if (!renkBiliniyor_[b]) continue;
    const Renk r = kazazedeKarari(canta_.kit()[b], t).renk;
    if (r != sonRenk_[b]) {
      olay(OlayTuru::RenkDegisti, t, b, sahneOf(b), Sebep::Goz, r, sonRenk_[b]);
      sonRenk_[b] = r;
    }
  }
  simdi_ += 1000;
}

// Her kazazedenin göz modülü: biten ölçümün sonucunu gönderir, çanta "ölç" dediyse başlar.
void Simulasyon::gozModulleri(uint32_t t) {
  uint8_t m[kMesajEnFazlaBayt];
  for (int i = 0; i < adet_; ++i) {
    if (bileklik_[i] < 0) continue;
    if (gozOlcuyor_[i] && farkMs(t, gozBitisMs_[i]) >= 0) {
      gozOlcuyor_[i] = false;
      GozTepkisi g = sahne_[i].durum(t).goz;
      if (sahne_[i].gozKapali) g = GozTepkisi::Bilinmiyor;
      canta_.mesajAl(m, gozMesaji(ayar_.kitNo, bileklik_[i], g, m), t);
      kolaEkranGonder(t);
    }
    if (canta_.gozIsteMesajiHazirla(bileklik_[i], t, m) > 0 && sensor_[i].bileklikTakili()) {
      gozOlcuyor_[i] = true;
      gozBitisMs_[i] = t + static_cast<uint32_t>(ayar_.modulMs);
    }
  }
}

void Simulasyon::kolaEkranGonder(uint32_t t) {
  uint8_t m[kMesajEnFazlaBayt];
  kol_.mesajAl(m, canta_.ekranMesajiHazirla(t, m), t);
}

// Kol ünitesinin mesajı çantaya gider; çanta hemen cevap verir: istenen QR'ın parçaları ve
// yeni ekran bilgisi.
void Simulasyon::cantayaGonder(const uint8_t m[], int n, uint32_t t) {
  if (n <= 0) return;
  canta_.mesajAl(m, n, t);
  uint8_t cevap[kMesajEnFazlaBayt];
  if (m[0] == static_cast<uint8_t>(MesajTuru::QrIste)) {
    for (int p = 0; p < canta_.qrParcaAdedi(); ++p) {
      kol_.mesajAl(cevap, canta_.qrParcaMesajiHazirla(p, cevap), t);
    }
  }
  kolaEkranGonder(t);
}

bool Simulasyon::bas(const char* dugme, uint32_t t) {
  const Gorunum& g = kol_.gorunum();
  for (int i = 0; i < g.dugmeSayisi; ++i) {
    if (std::strcmp(g.dugme[i], dugme) == 0) {
      uint8_t m[kMesajEnFazlaBayt];
      cantayaGonder(m, kol_.dugmeBas(i, t, m), t);
      return true;
    }
  }
  return false;  // ekranda böyle bir düğme yok
}

int Simulasyon::qrMetni(int kazazede, char* yazi, int boyut) {
  const uint32_t t = simdi_;
  kolaEkranGonder(t);
  if (kol_.gorunum().sayfa == Sayfa::Uyari) bas("Kal", t);  // ATT geldi: kimse yürümüyor
  if (kol_.gorunum().sayfa != Sayfa::Qr) {
    bas("Menü", t);
    bas("ATT: QR", t);
  }
  for (int i = 0; i <= kKitBoyu && kol_.gorunum().kazazede != kazazede; ++i) bas("Sonraki", t);
  const int n = kol_.qrUzunluk();
  if (kol_.gorunum().kazazede != kazazede || n == 0 || n >= boyut) return -1;
  for (int i = 0; i <= n; ++i) yazi[i] = kol_.qrYazi()[i];  // sondaki '\0' dahil
  return n;
}

// Personel kazazedenin bilekliğinin düğmesine basar. Yeni kazazedenin öyküsünü kol
// ünitesinden işaretler.
void Simulasyon::ziyaretBaslat(uint32_t t, bool yeni) {
  uint8_t m[kMesajEnFazlaBayt];
  canta_.mesajAl(m, dugmeMesaji(ayar_.kitNo, hedefBileklik_, m), t);
  kolaEkranGonder(t);
  is_ = Is::Ziyarette;
  sonEkran_ = kol_.bilgi().ekran;
  ekranBasMs_ = t;
  olay(OlayTuru::ZiyaretBasladi, t, hedefBileklik_, hedefSahne_);
  if (yeni) oykuIsaretle(t);
  if (is_ == Is::Ziyarette && sonEkran_ == Ekran::Bitti) ziyaretiBitir(t, OlayTuru::ZiyaretBitti);
}

// Menü → Öykü: sahnedeki öyküler sırayla işaretlenir. Uyarı varsa önce ona bakılır.
void Simulasyon::oykuIsaretle(uint32_t t) {
  const uint8_t oyku = sahne_[hedefSahne_].oyku;
  if (oyku == 0) return;
  uyariyaBak(t);
  bas("Menü", t);
  bas("Öykü", t);
  for (int i = 0; i < kOykuSayisi; ++i) {
    if ((oyku / kOykuDegeri[i]) % 2 == 1) bas("İşaretle", t);
    bas("Sonraki", t);
  }
  bas("Tamam", t);
}

// Kol ünitesi ziyaret sürerken başka bir kazazedenin kırmızıya döndüğünü söylüyorsa:
// uyarideGit ise ziyaret bırakılır, değilse personel kalır. Döner: ziyaret bırakıldı mı.
bool Simulasyon::uyariyaBak(uint32_t t) {
  if (kol_.gorunum().sayfa != Sayfa::Uyari) return false;
  if (!ayar_.uyarideGit) {
    bas("Kal", t);
    return false;
  }
  bas("Git", t);
  ziyaretiBitir(t, OlayTuru::Birakildi);
  return true;
}

void Simulasyon::ziyaretiBitir(uint32_t t, OlayTuru tur) {
  const Renk r = kazazedeKarari(canta_.kit()[hedefBileklik_], t).renk;
  olay(tur, t, hedefBileklik_, hedefSahne_, Sebep::Goz, r);
  renkBiliniyor_[hedefBileklik_] = true;
  sonRenk_[hedefBileklik_] = r;
  is_ = Is::Bos;
  hedefBileklik_ = -1;
  hedefSahne_ = -1;
}

void Simulasyon::personel(uint32_t t) {
  switch (is_) {
    case Is::Bos: {
      // Bakılmamış kazazede olup olmadığı değişince personel kol ünitesine söyler.
      if (bakilmamisVar() && !kol_.bakilmamis()) bas("Bakılmamış var", t);
      if (!bakilmamisVar() && kol_.bakilmamis()) bas("Hepsine bakıldı", t);
      const Gorunum& g = kol_.gorunum();
      if (g.sayfa != Sayfa::Git) return;  // gidilecek kazazede yok: bekler
      const Sebep sebep = kol_.bilgi().sebep;
      if (g.kazazede < 0) {
        // Sahnede sıradaki bakılmamış kazazede; kitteki ilk boş bileklik.
        hedefSahne_ = -1;
        for (int i = 0; i < adet_ && hedefSahne_ < 0; ++i) {
          if (bileklik_[i] < 0) hedefSahne_ = i;
        }
        hedefBileklik_ = -1;
        for (int b = 0; b < kKitBoyu && hedefBileklik_ < 0; ++b) {
          if (!kullanimda(canta_.kit()[b], t) && sahneOf(b) < 0) hedefBileklik_ = b;
        }
        if (hedefSahne_ < 0 || hedefBileklik_ < 0) return;
      } else {
        hedefBileklik_ = g.kazazede;
        hedefSahne_ = sahneOf(g.kazazede);
      }
      olay(OlayTuru::YolaCikti, t, hedefBileklik_, hedefSahne_, sebep);
      is_ = Is::Yolda;
      isBitisMs_ = t + static_cast<uint32_t>(ayar_.yurumeMs);
      return;
    }
    case Is::Yolda: {
      // Yürürken kol ünitesi başka bir kazazedenin kırmızıya döndüğünü (ya da kırmızıda
      // nefesinin geri geldiğini) gösterirse ona gidilir.
      const Gorunum& g = kol_.gorunum();
      const Sebep sebep = kol_.bilgi().sebep;
      const bool kirmizi = g.sayfa == Sayfa::Git && acilGit(sebep, kol_.bilgi().siraRenk);
      if (ayar_.uyarideGit && kirmizi && g.kazazede != hedefBileklik_) {
        hedefBileklik_ = g.kazazede;
        hedefSahne_ = sahneOf(g.kazazede);
        olay(OlayTuru::YolaCikti, t, hedefBileklik_, hedefSahne_, sebep);
        isBitisMs_ = t + static_cast<uint32_t>(ayar_.yurumeMs);
        return;
      }
      if (farkMs(t, isBitisMs_) < 0) return;
      const bool yeni = bileklik_[hedefSahne_] < 0;
      if (yeni) bileklik_[hedefSahne_] = hedefBileklik_;  // yeni kazazede: bileklik takılır
      if (sensor_[hedefSahne_].sorunVar()) {
        is_ = Is::Duzeltiyor;
        isBitisMs_ = t + static_cast<uint32_t>(ayar_.duzeltmeMs);
        return;
      }
      ziyaretBaslat(t, yeni);
      return;
    }
    case Is::Duzeltiyor:
      if (farkMs(t, isBitisMs_) < 0) return;
      sensor_[hedefSahne_].duzelt(t);
      olay(OlayTuru::SensorDuzeltildi, t, hedefBileklik_, hedefSahne_);
      ziyaretBaslat(t, false);
      return;
    case Is::Ziyarette:
      break;
  }

  // Ziyaret: kol ünitesindeki işi kazazedenin gerçek durumuna göre yapar. Çanta ziyareti bu
  // saniye güncelledi (canta_.saniye).
  if (uyariyaBak(t)) return;
  const Ekran ekran = kol_.bilgi().ekran;
  if (ekran != sonEkran_) {
    sonEkran_ = ekran;
    ekranBasMs_ = t;
  }
  if (sonEkran_ == Ekran::Bitti) {
    ziyaretiBitir(t, OlayTuru::ZiyaretBitti);
    return;
  }
  const int32_t gecen = farkMs(t, ekranBasMs_);
  const SanalKazazede& s = sahne_[hedefSahne_];
  SanalSensorler& sensor = sensor_[hedefSahne_];
  const Fizyoloji f = s.durum(t);
  const bool cevapZamani = gecen >= ayar_.cevapMs;
  uint8_t m[kMesajEnFazlaBayt];
  switch (sonEkran_) {
    case Ekran::Tur:
      if (cevapZamani) bas(yasDugmesi(s.yas), t);
      break;
    case Ekran::SensorTak:
      if (gecen >= ayar_.sensorTakmaMs && !sensor.bileklikTakili()) sensor.bileklikVeSolunumTak(t);
      break;
    case Ekran::GozOlc:
      // Göz açıksa modül kendiliğinden ölçer. Kapalıysa personel kapağı elle açar.
      if (s.gozKapali && gecen >= ayar_.gozOlcmeMs) {
        canta_.mesajAl(m, gozMesaji(ayar_.kitNo, hedefBileklik_, f.goz, m), t);
        kolaEkranGonder(t);
      }
      break;
    case Ekran::Olcuyor:
      if (gecen >= ayar_.enUzunBeklemeMs) {
        bas("Menü", t);
        bas("Ziyareti bitir", t);
        ziyaretiBitir(t, OlayTuru::Atlandi);
        return;
      }
      break;
    default:
      break;
  }
  if (kol_.bilgi().ekran == Ekran::Bitti) ziyaretiBitir(t, OlayTuru::ZiyaretBitti);
}

void Simulasyon::olayYaz(const Olay& o, char* yazi, int boyut) const {
  const size_t n = static_cast<size_t>(boyut);
  const unsigned dk = o.zamanMs / 60000u;
  const unsigned sn = (o.zamanMs / 1000u) % 60u;
  char kim[80];
  if (o.bileklik >= 0 && o.sahne >= 0) {
    std::snprintf(kim, sizeof kim, "H%02d (%s)", o.bileklik + 1, sahne_[o.sahne].ad);
  } else if (o.bileklik >= 0) {
    std::snprintf(kim, sizeof kim, "H%02d", o.bileklik + 1);
  } else {
    kim[0] = '\0';
  }
  switch (o.tur) {
    case OlayTuru::YolaCikti:
      if (o.sebep == Sebep::YeniKazazede) {
        const char* yeniAd = "?";
        if (o.sahne >= 0) yeniAd = sahne_[o.sahne].ad;
        std::snprintf(yazi, n, "%02u:%02u  sıradaki: yeni kazazede (%s), H%02d takılacak", dk, sn,
                      yeniAd, o.bileklik + 1);
      } else {
        std::snprintf(yazi, n, "%02u:%02u  sıradaki: %s, sebep: %s", dk, sn, kim, sebepAdi(o.sebep));
      }
      break;
    case OlayTuru::SensorDuzeltildi:
      std::snprintf(yazi, n, "%02u:%02u  %s: sensör yerine takıldı", dk, sn, kim);
      break;
    case OlayTuru::ZiyaretBasladi:
      std::snprintf(yazi, n, "%02u:%02u  %s: ziyaret başladı", dk, sn, kim);
      break;
    case OlayTuru::ZiyaretBitti:
      std::snprintf(yazi, n, "%02u:%02u  %s: ziyaret bitti, %s", dk, sn, kim, renkAdi(o.renk));
      break;
    case OlayTuru::Atlandi:
      std::snprintf(yazi, n, "%02u:%02u  %s: ölçüm gelmedi, ziyaret atlandı, %s", dk, sn, kim,
                    renkAdi(o.renk));
      break;
    case OlayTuru::Birakildi:
      std::snprintf(yazi, n, "%02u:%02u  %s: başka kazazede kırmızıya döndü, ziyaret bırakıldı, %s",
                    dk, sn, kim, renkAdi(o.renk));
      break;
    case OlayTuru::RenkDegisti:
      std::snprintf(yazi, n, "%02u:%02u  %s: renk %s → %s", dk, sn, kim, renkAdi(o.onceki),
                    renkAdi(o.renk));
      break;
    case OlayTuru::AttGeldi:
      std::snprintf(yazi, n, "%02u:%02u  ATT geldi", dk, sn);
      break;
  }
}
