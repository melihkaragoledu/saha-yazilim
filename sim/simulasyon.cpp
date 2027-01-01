// Simülasyon. Açıklama simulasyon.h dosyasının başında.

#include "simulasyon.h"

#include <cstdio>
#include <cstring>

namespace {

const char* sebepAdi(Sebep s) {
  switch (s) {
    case Sebep::NabizDurdu: return "nabzı durdu";
    case Sebep::Kotulesti: return "kötüleşti";
    case Sebep::NabizDondu: return "nabzı geri geldi";
    case Sebep::IlkBakis: return "ilk bakış";
    default: return "sensör";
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
    : ayar_(ayar), canta_(ayar.kitNo), rastgele_(ayar.tohum) {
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

int Simulasyon::bakilmamis() const {
  for (int i = 0; i < adet_; ++i) {
    if (bileklik_[i] < 0) return i;
  }
  return -1;
}

int Simulasyon::bosBileklik(uint32_t t) const {
  for (int b = 0; b < kKitBoyu; ++b) {
    if (!kullanimda(canta_.kit()[b], t) && sahneOf(b) < 0) return b;
  }
  return -1;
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
  // 2. Merkez kayıtları günceller.
  canta_.saniye(t);
  // 3. Personel.
  personel(t);
  // 4. Renk değişimleri (ilk bakışı bitmiş kazazedelerde).
  for (int b = 0; b < kKitBoyu; ++b) {
    if (!renkBiliniyor_[b]) continue;
    const Renk r = kazazedeKarari(canta_.kit()[b], t).renk;
    if (r != sonRenk_[b]) {
      olay(OlayTuru::RenkDegisti, t, b, sahneOf(b), Sebep::Sensor, r, sonRenk_[b]);
      sonRenk_[b] = r;
    }
  }
  simdi_ += 1000;
}

// Tablet hedeften başka biri için "ÖNCE BURAYA GİT" yazıyor mu?
bool Simulasyon::acilCagri(uint32_t t) const {
  const EkranBilgisi e = canta_.ekranBilgisi(t);
  return e.siraVar && e.siraKazazede != hedefBileklik_ && acilGit(e.sebep, e.siraRenk);
}

// Gidilecek kazazede varsa personel yürümeye başlar.
void Simulasyon::yolaCik(uint32_t t) {
  const EkranBilgisi e = canta_.ekranBilgisi(t);
  const int yeni = bakilmamis();
  const int bos = bosBileklik(t);
  // Tabletin gösterdiği kazazede bekleyebilir mi? Yalnız cihaz kontrolü ise bekler.
  const bool beklemez = e.siraVar && e.sebep != Sebep::Sensor;
  bool yeniye = false;
  if (!beklemez && yeni >= 0 && bos >= 0) {
    hedefSahne_ = yeni;
    hedefBileklik_ = bos;
    yeniye = true;
  } else if (e.siraVar) {
    hedefBileklik_ = e.siraKazazede;
    hedefSahne_ = sahneOf(e.siraKazazede);
  } else {
    if (e.baskaSor) canta_.baskaYok(t);  // herkese bakıldı ya da bileklik kalmadı
    return;
  }
  olay(OlayTuru::YolaCikti, t, hedefBileklik_, hedefSahne_,
       yeniye ? Sebep::IlkBakis : e.sebep);
  olaylar_.back().yeni = yeniye;
  is_ = Is::Yolda;
  isBitisMs_ = t + static_cast<uint32_t>(ayar_.yurumeMs);
}

void Simulasyon::bakisBaslat(uint32_t t) {
  is_ = Is::Bakiyor;
  bakisBasMs_ = t;
  yasMs_ = t;
  tekDeger_ = false;
  olay(OlayTuru::BakisBasladi, t, hedefBileklik_, hedefSahne_);
}

void Simulasyon::bakisiBitir(uint32_t t, OlayTuru tur) {
  if (tur != OlayTuru::Birakildi) canta_.bakildi(hedefBileklik_, t);
  const Kazazede& k = canta_.kit()[hedefBileklik_];
  const Renk r = kazazedeKarari(k, t).renk;
  olay(tur, t, hedefBileklik_, hedefSahne_, Sebep::Sensor, r);
  if (k.olculdu) {
    renkBiliniyor_[hedefBileklik_] = true;
    sonRenk_[hedefBileklik_] = r;
  }
  // Cihazları takamadan gitti: tablet bu kazazedeyi bilmez, sonra yeniden başlanır.
  if (!kullanimda(k, t)) bileklik_[hedefSahne_] = -1;
  is_ = Is::Bos;
  hedefBileklik_ = -1;
  hedefSahne_ = -1;
}

void Simulasyon::personel(uint32_t t) {
  if (is_ == Is::Bos) {
    yolaCik(t);
    return;
  }
  // Yolda ya da bakarken: tablet acil birini gösterirse ona gidilir.
  if (is_ != Is::Duzeltiyor && ayar_.uyarideGit && acilCagri(t)) {
    if (is_ == Is::Bakiyor) {
      bakisiBitir(t, OlayTuru::Birakildi);
      return;
    }
    yolaCik(t);
    return;
  }
  if (is_ == Is::Bakiyor) {
    bakisSaniyesi(t);
    return;
  }
  if (farkMs(t, isBitisMs_) < 0) return;  // yürüyor ya da cihazı düzeltiyor
  if (is_ == Is::Duzeltiyor) {
    sensor_[hedefSahne_].duzelt();
    olay(OlayTuru::SensorDuzeltildi, t, hedefBileklik_, hedefSahne_);
    bakisBaslat(t);
    return;
  }
  bileklik_[hedefSahne_] = hedefBileklik_;  // vardı; yeni kazazedeye bileklik verilir
  if (sensor_[hedefSahne_].sorunVar()) {
    is_ = Is::Duzeltiyor;
    isBitisMs_ = t + static_cast<uint32_t>(ayar_.duzeltmeMs);
    return;
  }
  bakisBaslat(t);
}

// Kazazedenin başında: yaş, olay, cihazlar, sonra değerler beklenir ve "Baktım".
void Simulasyon::bakisSaniyesi(uint32_t t) {
  const int b = hedefBileklik_;
  const SanalKazazede& s = sahne_[hedefSahne_];
  SanalSensorler& sensor = sensor_[hedefSahne_];
  const Kazazede& k = canta_.kit()[b];
  const int32_t gecen = farkMs(t, bakisBasMs_);

  if (!k.turSecildi) {
    if (gecen < ayar_.cevapMs) return;
    canta_.yasSec(b, s.yas);
    for (int i = 0; i < kOykuSayisi; ++i) {
      if ((s.oyku / kOykuDegeri[i]) % 2 == 1) canta_.olayDokun(b, static_cast<Oyku>(i));
    }
    yasMs_ = t;
    return;
  }
  if (!sensor.takildi()) {
    if (farkMs(t, yasMs_) >= ayar_.sensorTakmaMs) sensor.cihazlariTak(s);
    return;
  }

  const Bulgular bulgu = anlikBulgular(k, t);
  const Renk renk = triyaj(bulgu).renk;
  if (!k.olculdu && renk == Renk::Kirmizi) {  // etiketle ve geç
    bakisiBitir(t, OlayTuru::BakisBitti);
    return;
  }
  if (renk == Renk::Belirsiz) {  // hiç değer yok
    tekDeger_ = false;
    if (gecen >= ayar_.enUzunBeklemeMs) bakisiBitir(t, OlayTuru::Atlandi);
    return;
  }
  if (degerEksik(bulgu)) {  // biri geldi, öteki bir süre beklenir
    if (!tekDeger_) tekDegerMs_ = t;
    tekDeger_ = true;
    if (farkMs(t, tekDegerMs_) < ayar_.tekDegerMs) return;
  }
  if (!k.olculdu || gecen >= ayar_.tekrarBakisMs) bakisiBitir(t, OlayTuru::BakisBitti);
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
      if (o.yeni) {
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
    case OlayTuru::BakisBasladi:
      std::snprintf(yazi, n, "%02u:%02u  %s: bakış başladı", dk, sn, kim);
      break;
    case OlayTuru::BakisBitti:
      std::snprintf(yazi, n, "%02u:%02u  %s: bakış bitti, %s", dk, sn, kim, renkAdi(o.renk));
      break;
    case OlayTuru::Atlandi:
      std::snprintf(yazi, n, "%02u:%02u  %s: ölçüm gelmedi, yine de bakıldı, %s", dk, sn, kim,
                    renkAdi(o.renk));
      break;
    case OlayTuru::Birakildi:
      std::snprintf(yazi, n, "%02u:%02u  %s: başka kazazede kırmızıya döndü, bakış yarıda kaldı, %s",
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
