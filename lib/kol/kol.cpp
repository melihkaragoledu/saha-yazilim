// Kol ünitesi. Kurallar kol.h dosyasının başında.

#include "kol.h"

#include <cstdio>

namespace {

void satirYaz(char hedef[], const char* yazi) { std::snprintf(hedef, kSatirBoyu, "%s", yazi); }

// "H-03'e git": ek, sayının okunuşuna göre değişir (bir'e, iki'ye, altı'ya, dokuz'a, on'a).
const char* gitEki(int kazazede) {
  const char* ekler[kKitBoyu] = {"'e", "'ye", "'e", "'e", "'e", "'ya", "'ye", "'e", "'a", "'a"};
  if (kazazede < 0 || kazazede >= kKitBoyu) return "'e";
  return ekler[kazazede];
}

const char* renkYazisi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return "KIRMIZI";
    case Renk::Sari: return "SARI";
    case Renk::Yesil: return "YEŞİL";
    default: return "BELİRSİZ";
  }
}

const char* sebepYazisi(Sebep s) {
  switch (s) {
    case Sebep::Kotulesti: return "Durumu kötüleşti";
    case Sebep::KritikDeger: return "Kritik değer var";
    case Sebep::IlkBakis: return "İlk bakış yapılmadı";
    case Sebep::YeniKazazede: return "Boş bilekliği tak, düğmesine bas";
    case Sebep::Sensor: return "Sensörü yerine tak";
    default: return "Bilincini yeniden sor";
  }
}

const char* oykuYazisi(int i) {
  const char* adlar[kOykuSayisi] = {"Düşme", "Kafa çarpması", "Bayılma", "Enkaz altında kalma",
                                    "Yanık"};
  return adlar[i];
}

const char* durumYazisi(SensorDurumu d) {
  switch (d) {
    case SensorDurumu::BagliDegil: return "bağlı değil";
    case SensorDurumu::Okuyor: return "okuyor";
    case SensorDurumu::Gecerli: return "geçerli";
    case SensorDurumu::Kararsiz: return "kararsız";
    case SensorDurumu::TemasYok: return "temas yok";
    default: return "kayıp";
  }
}

// Bilinmeyen değer (-1) ekranda "-" yazılır.
void sayiYazisi(char hedef[12], int v) {
  if (v < 0) {
    std::snprintf(hedef, 12, "-");
  } else {
    std::snprintf(hedef, 12, "%d", v);
  }
}

}  // namespace

const int* titresimDeseni(Titresim t) {
  static const int yok[] = {0};
  static const int ikiKisa[] = {150, 600, 150, 0};
  static const int kisa[] = {400, 0};
  static const int acil[] = {150, 100, 150, 100, 150, 100, 150, 100, 150, 100, 150, 0};
  switch (t) {
    case Titresim::IkiKisa: return ikiKisa;
    case Titresim::Kisa: return kisa;
    case Titresim::Acil: return acil;
    default: return yok;
  }
}

void TitresimMotoru::baslat(Titresim t, uint32_t simdiMs) {
  const bool caliyor = farkMs(simdiMs, basMs_) < desenSuresi(titresimDeseni(calan_));
  if (caliyor && static_cast<int>(t) < static_cast<int>(calan_)) return;  // çalan daha güçlü
  calan_ = t;
  basMs_ = simdiMs;
}

bool TitresimMotoru::acik(uint32_t simdiMs) const {
  return desenAcik(titresimDeseni(calan_), farkMs(simdiMs, basMs_));
}

bool qrResmiYap(const char* yazi, uint8_t resim[kQrResimBayt]) {
  // Kütüphanenin çalışma yeri. static: ESP32'nin küçük yığınına konmaz.
  static uint8_t gecici[kQrResimBayt];
  return qrcodegen_encodeText(yazi, gecici, resim, qrcodegen_Ecc_LOW, qrcodegen_VERSION_MIN,
                              qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true);
}

KolUnitesi::KolUnitesi(int kitNo) : kitNo_(kitNo) { sayfaKur(0); }

Titresim KolUnitesi::titresimAl() {
  const Titresim t = titresim_;
  titresim_ = Titresim::Yok;
  return t;
}

void KolUnitesi::titret(Titresim t) {
  if (static_cast<int>(t) > static_cast<int>(titresim_)) titresim_ = t;  // güçlüsü kalır
}

bool KolUnitesi::ziyaretSuruyor() const {
  return e_.ziyaretKazazede >= 0 && e_.ekran != Ekran::Bitti;
}

// Ziyaret sürerken başka bir kazazede kırmızıya döndü.
bool KolUnitesi::uyariVar() const {
  if (!ziyaretSuruyor() || !e_.siraVar) return false;
  if (e_.sebep != Sebep::Kotulesti || e_.siraRenk != Renk::Kirmizi) return false;
  return e_.siraKazazede != kalKazazede_;
}

Sayfa KolUnitesi::hangiSayfa() const {
  if (!baglantiVar_) return Sayfa::Bekle;
  if (uyariVar()) return Sayfa::Uyari;       // uyarı her sayfanın önüne geçer
  if (acik_ != Sayfa::Bekle) return acik_;   // personelin açtığı sayfa
  if (ziyaretSuruyor()) return Sayfa::Soru;
  if (e_.siraVar) return Sayfa::Git;
  return Sayfa::Bekle;
}

int KolUnitesi::sonrakiBileklik(int kazazede) const {
  int deger = 1;  // bilekliğin değeri: H01 1, H02 2, H03 4...
  for (int i = 0; i < kKitBoyu; ++i) {
    if (i > kazazede && (e_.kullanilan / deger) % 2 == 1) return i;
    deger = deger * 2;
  }
  return -1;
}

// --- Gelen mesajlar ---

// Ziyaretin sorusu personel cevaplamadan değiştiyse (sensör okuma gönderdi, ziyaret
// kendiliğinden bitti) iki kısa titreşim: personel ekrana baksın.
void KolUnitesi::ekranIzle(const EkranBilgisi& yeni) {
  const bool ayniZiyaret = yeni.ziyaretKazazede == e_.ziyaretKazazede;
  const bool degisti = ayniZiyaret && e_.ekran != Ekran::Bitti && yeni.ekran != e_.ekran;
  const bool cevapla = cevapVar_ && cevapEkrani_ == e_.ekran;
  if (degisti && !cevapla) titret(Titresim::IkiKisa);
  if (!ayniZiyaret || yeni.ekran != e_.ekran) cevapVar_ = false;
}

bool KolUnitesi::mesajAl(const uint8_t m[], int uzunluk, uint32_t simdiMs) {
  MesajTuru tur = MesajTuru::Ekran;
  int kit = 0;
  int kazazede = -1;
  if (!baslikOku(m, uzunluk, tur, kit, kazazede)) return false;  // bozuk mesaj
  if (kit != kitNo_) return false;                               // başka kitin mesajı

  if (tur == MesajTuru::Ekran) {
    EkranBilgisi e;
    if (!ekranOku(m, e)) return false;
    ekranIzle(e);
    e_ = e;
    ekranGeldi_ = true;
    ekranMs_ = simdiMs;
    baglantiVar_ = true;
    sayfaKur(simdiMs);
    return true;
  }
  if (tur == MesajTuru::QrParca) {
    if (!qrParcaEkle(toplayici_, m, uzunluk, kitNo_)) return false;  // metin tamamlanmadı
    if (acik_ != Sayfa::Qr || toplayici_.kazazede != qrKazazede_) return false;  // istenmeyen
    for (int i = 0; i <= toplayici_.uzunluk; ++i) qrYazi_[i] = toplayici_.yazi[i];
    qrUzunluk_ = toplayici_.uzunluk;
    qrKenar_ = 0;
    if (qrResmiYap(qrYazi_, qrResim_)) qrKenar_ = qrcodegen_getSize(qrResim_);
    sayfaKur(simdiMs);
    return true;
  }
  if (tur == MesajTuru::Degerler) {
    Degerler d;
    if (!degerOku(m, d)) return false;
    if (acik_ != Sayfa::Test || kazazede != testKazazede_) return false;  // istenmeyen
    if (degerGeldi_ && d.renk != d_.renk) renkDegistiSn_ = farkMs(simdiMs, testBasMs_) / 1000;
    d_ = d;
    degerGeldi_ = true;
    sayfaKur(simdiMs);
    return true;
  }
  return false;  // kol ünitesine gelmeyen tür
}

int KolUnitesi::saniye(uint32_t simdiMs, uint8_t m[]) {
  baglantiVar_ = ekranGeldi_ && farkMs(simdiMs, ekranMs_) < kBaglantiMs;
  int n = 0;
  if (acik_ == Sayfa::Qr) {
    if (farkMs(simdiMs, qrDugmeMs_) >= kQrKapanmaMs) {
      acik_ = Sayfa::Bekle;  // gizlilik: QR kendiliğinden kapanır, metin silinir
      qrUzunluk_ = 0;
      qrYazi_[0] = '\0';
    } else if (farkMs(simdiMs, qrIstekMs_) >= kQrYenilemeMs) {
      n = qrIste(simdiMs, m);  // dinamik QR: metin son değerlerle yeniden hazırlanır
    }
  }
  if (g_.sayfa == Sayfa::Uyari && farkMs(simdiMs, uyariMs_) >= kUyariTekrarMs) {
    titret(Titresim::Acil);
    uyariMs_ = simdiMs;
  }
  sayfaKur(simdiMs);
  return n;
}

// --- Düğmeler ---

int KolUnitesi::girisGonder(Giris g, Yas yas, uint8_t m[]) {
  cevapVar_ = true;
  cevapEkrani_ = e_.ekran;
  return girisMesaji(kitNo_, e_.ziyaretKazazede, e_.ekran, g, yas, m);
}

int KolUnitesi::qrIste(uint32_t simdiMs, uint8_t m[]) {
  qrIstekMs_ = simdiMs;
  return qrIsteMesaji(kitNo_, qrKazazede_, m);
}

int KolUnitesi::testIste(uint32_t simdiMs, uint8_t m[]) {
  testBasMs_ = simdiMs;
  degerGeldi_ = false;
  renkDegistiSn_ = -1;
  return testIsteMesaji(kitNo_, testKazazede_, m);
}

int KolUnitesi::dugmeBas(int i, uint32_t simdiMs, uint8_t m[]) {
  if (i < 0 || i >= g_.dugmeSayisi) return 0;
  int n = 0;
  switch (isler_[i]) {
    case Is::Menu:
      acik_ = Sayfa::Menu;
      break;
    case Is::Geri:
      acik_ = Sayfa::Bekle;
      break;
    case Is::Bakilmamis:
      bakilmamis_ = !bakilmamis_;
      n = bakilmamisMesaji(kitNo_, bakilmamis_, m);
      break;
    case Is::Yetiskin:
      n = girisGonder(Giris::Tur, Yas::Yetiskin, m);
      break;
    case Is::Cocuk:
      n = girisGonder(Giris::Tur, Yas::Cocuk, m);
      break;
    case Is::Bebek:
      n = girisGonder(Giris::Tur, Yas::Bebek, m);
      break;
    case Is::Evet:
      n = girisGonder(Giris::Evet, Yas::Yetiskin, m);
      break;
    case Is::Hayir:
      n = girisGonder(Giris::Hayir, Yas::Yetiskin, m);
      break;
    case Is::MaskeYok:
      n = girisGonder(Giris::MaskeYok, Yas::Yetiskin, m);
      break;
    case Is::Bitir:
    case Is::Git:
      // Ziyaret biter, o ana kadar girilenler kayda yazılır.
      acik_ = Sayfa::Bekle;
      n = girisGonder(Giris::Atla, Yas::Yetiskin, m);
      break;
    case Is::Kal:
      kalKazazede_ = e_.siraKazazede;
      break;
    case Is::Oyku:
      acik_ = Sayfa::Oyku;
      oykuKazazede_ = e_.ziyaretKazazede;
      oykuSira_ = 0;
      break;
    case Is::Isaretle: {
      const int d = kOykuDegeri[oykuSira_];  // bkz. akis.h
      const bool var = (oyku_[oykuKazazede_] / d) % 2 == 0;  // işaretli değilse işaretlenir
      if (var) {
        oyku_[oykuKazazede_] = oyku_[oykuKazazede_] + d;
      } else {
        oyku_[oykuKazazede_] = oyku_[oykuKazazede_] - d;
      }
      n = oykuMesaji(kitNo_, oykuKazazede_, static_cast<Oyku>(oykuSira_), var, m);
      break;
    }
    case Is::OykuSonraki:
      oykuSira_ = (oykuSira_ + 1) % kOykuSayisi;
      break;
    case Is::Qr:
      acik_ = Sayfa::Qr;
      qrKazazede_ = -1;  // önce olay özeti
      qrDugmeMs_ = simdiMs;
      qrUzunluk_ = 0;
      n = qrIste(simdiMs, m);
      break;
    case Is::QrSonraki:
      qrKazazede_ = sonrakiBileklik(qrKazazede_);  // sonuncudan sonra yine olay özeti
      qrDugmeMs_ = simdiMs;
      qrUzunluk_ = 0;
      n = qrIste(simdiMs, m);
      break;
    case Is::Kapat:
      if (acik_ == Sayfa::Test) n = testIsteMesaji(kitNo_, -1, m);  // test bitti
      acik_ = Sayfa::Bekle;
      qrUzunluk_ = 0;
      qrYazi_[0] = '\0';
      break;
    case Is::Test:
      acik_ = Sayfa::Test;
      testKazazede_ = sonrakiBileklik(-1);
      if (testKazazede_ < 0) testKazazede_ = 0;  // bileklik kullanımda değil: H-01
      n = testIste(simdiMs, m);
      break;
    case Is::TestSonraki:
      testKazazede_ = sonrakiBileklik(testKazazede_);
      if (testKazazede_ < 0) testKazazede_ = sonrakiBileklik(-1);  // baştan
      if (testKazazede_ < 0) testKazazede_ = 0;
      n = testIste(simdiMs, m);
      break;
    case Is::Sifirla:
      testBasMs_ = simdiMs;  // süre baştan; renk değişimi şimdiki renkten sayılır
      renkDegistiSn_ = -1;
      break;
  }
  sayfaKur(simdiMs);
  return n;
}

// --- Sayfalar ---

void KolUnitesi::dugmeEkle(Is is, const char* yazi) {
  if (g_.dugmeSayisi >= kDugmeEnFazla) return;
  isler_[g_.dugmeSayisi] = is;
  std::snprintf(g_.dugme[g_.dugmeSayisi], kDugmeBoyu, "%s", yazi);
  g_.dugmeSayisi++;
}

void KolUnitesi::sayfaKur(uint32_t simdiMs) {
  const Sayfa onceki = g_.sayfa;
  if (!ziyaretSuruyor()) kalKazazede_ = -1;  // "Kal" yalnız o ziyaret için
  g_ = Gorunum{};
  g_.sayfa = hangiSayfa();
  switch (g_.sayfa) {
    case Sayfa::Bekle: bekleSayfasi(); break;
    case Sayfa::Git: gitSayfasi(); break;
    case Sayfa::Soru: soruSayfasi(); break;
    case Sayfa::Uyari: uyariSayfasi(); break;
    case Sayfa::Menu: menuSayfasi(); break;
    case Sayfa::Oyku: oykuSayfasi(); break;
    case Sayfa::Qr: qrSayfasi(); break;
    case Sayfa::Test: testSayfasi(simdiMs); break;
  }

  // Titreşim.
  if (g_.sayfa == Sayfa::Uyari && onceki != Sayfa::Uyari) {
    titret(Titresim::Acil);
    uyariMs_ = simdiMs;
  }
  if (g_.sayfa == Sayfa::Git) {
    if (e_.siraKazazede != sonHedef_) {
      const bool kirmizi = e_.sebep == Sebep::Kotulesti && e_.siraRenk == Renk::Kirmizi;
      if (kirmizi && onceki != Sayfa::Uyari) {
        titret(Titresim::Acil);
      } else {
        titret(Titresim::Kisa);
      }
    }
    sonHedef_ = e_.siraKazazede;
  } else {
    sonHedef_ = -2;
  }
}

// Bekle ve Git sayfalarının altı: biten son ziyaretin sonucu ("Son: H-02 SARI"),
// bakılmamış kazazede düğmesi ve menü.
void KolUnitesi::alttakiler() {
  if (e_.ziyaretKazazede >= 0 && e_.ekran == Ekran::Bitti) {
    std::snprintf(g_.satir2, kSatirBoyu, "Son: H-%02d %s", e_.ziyaretKazazede + 1,
                  renkYazisi(e_.karar.renk));
  }
  if (bakilmamis_) {
    satirYaz(g_.satir3, "Bakılmamış kazazede var");
    dugmeEkle(Is::Bakilmamis, "Hepsine bakıldı");
  } else {
    dugmeEkle(Is::Bakilmamis, "Bakılmamış var");
  }
  dugmeEkle(Is::Menu, "Menü");
}

void KolUnitesi::bekleSayfasi() {
  if (!baglantiVar_) {
    satirYaz(g_.baslik, "Bağlantı yok");
    satirYaz(g_.satir1, "Çantaya yaklaş");
    return;
  }
  satirYaz(g_.baslik, "Bekle");
  if (e_.kalanSn >= 0) {
    int dakika = (e_.kalanSn + 59) / 60;  // yukarı yuvarlanır
    if (dakika < 1) dakika = 1;
    std::snprintf(g_.satir1, kSatirBoyu, "Sıradaki bilinç sorusu %d dk sonra", dakika);
  } else {
    satirYaz(g_.satir1, "Gidilecek kazazede yok");
  }
  alttakiler();
}

void KolUnitesi::gitSayfasi() {
  const int k = e_.siraKazazede;
  g_.kazazede = k;
  g_.renk = e_.siraRenk;
  if (k < 0) {
    satirYaz(g_.baslik, "Yeni kazazedeye git");
  } else {
    std::snprintf(g_.baslik, kSatirBoyu, "H-%02d%s git", k + 1, gitEki(k));
  }
  satirYaz(g_.satir1, sebepYazisi(e_.sebep));
  alttakiler();
}

void KolUnitesi::soruSayfasi() {
  g_.kazazede = e_.ziyaretKazazede;
  g_.renk = e_.karar.renk;
  std::snprintf(g_.baslik, kSatirBoyu, "H-%02d", e_.ziyaretKazazede + 1);
  switch (e_.ekran) {
    case Ekran::Tur:
      satirYaz(g_.satir1, "Kaç yaşında?");
      satirYaz(g_.satir2, "Çocuk 1-8 yaş, bebek 1 yaşından küçük");
      dugmeEkle(Is::Yetiskin, "Yetişkin");
      dugmeEkle(Is::Cocuk, "Çocuk");
      dugmeEkle(Is::Bebek, "Bebek");
      break;
    case Ekran::SensorTak:
      satirYaz(g_.satir1, "Bilekliği ve solunum sensörünü tak");
      satirYaz(g_.satir2, "Ölçüm başlayınca ekran kendiliğinden geçer");
      break;
    case Ekran::Komuta:
      satirYaz(g_.satir1, "Basit bir komutu yapıyor mu?");
      satirYaz(g_.satir2, "Ör. \"Elimi sık\" de");
      dugmeEkle(Is::Evet, "Evet");
      dugmeEkle(Is::Hayir, "Hayır");
      break;
    case Ekran::AvpuGoz:
      satirYaz(g_.satir1, "Gözleri açık, etrafına bakıyor mu?");
      dugmeEkle(Is::Evet, "Evet");
      dugmeEkle(Is::Hayir, "Hayır");
      break;
    case Ekran::AvpuSes:
      satirYaz(g_.satir1, "Seslenince tepki veriyor mu?");
      satirYaz(g_.satir2, "Göz açıyor, ses çıkarıyor ya da kıpırdıyor mu?");
      dugmeEkle(Is::Evet, "Evet");
      dugmeEkle(Is::Hayir, "Hayır");
      break;
    case Ekran::AvpuAgri:
      satirYaz(g_.satir1, "Acıtınca uygun tepki veriyor mu?");
      satirYaz(g_.satir2, "Acıyan yeri itiyor ya da çekiyor mu?");
      dugmeEkle(Is::Evet, "Evet");
      dugmeEkle(Is::Hayir, "Hayır");
      break;
    case Ekran::MaskeTak:
      satirYaz(g_.satir1, "Göz maskesini tak");
      satirYaz(g_.satir2, "Ölçüm başlayınca ekran kendiliğinden geçer");
      dugmeEkle(Is::MaskeYok, "Maske yok");
      break;
    default:  // Olcuyor
      satirYaz(g_.satir1, "Ölçülüyor, bekle");
      satirYaz(g_.satir2, "Sensörler yerinde mi, bak");
      break;
  }
  dugmeEkle(Is::Menu, "Menü");
}

void KolUnitesi::uyariSayfasi() {
  g_.kazazede = e_.siraKazazede;
  g_.renk = Renk::Kirmizi;
  std::snprintf(g_.baslik, kSatirBoyu, "H-%02d KIRMIZIYA DÖNDÜ", e_.siraKazazede + 1);
  satirYaz(g_.satir1, "Bu ziyareti bırakıp gidilsin mi?");
  std::snprintf(g_.satir2, kSatirBoyu, "H-%02d için girilenler kayda yazılır",
                e_.ziyaretKazazede + 1);
  dugmeEkle(Is::Git, "Git");
  dugmeEkle(Is::Kal, "Kal");
}

void KolUnitesi::menuSayfasi() {
  satirYaz(g_.baslik, "Menü");
  if (e_.ziyaretKazazede >= 0) {
    std::snprintf(g_.satir1, kSatirBoyu, "Öykü: H-%02d", e_.ziyaretKazazede + 1);
    dugmeEkle(Is::Oyku, "Öykü");
  }
  if (ziyaretSuruyor()) {
    dugmeEkle(Is::Bitir, "Ziyareti bitir");
  } else {
    dugmeEkle(Is::Test, "Test modu");
  }
  dugmeEkle(Is::Qr, "ATT: QR");
  dugmeEkle(Is::Geri, "Geri");
}

void KolUnitesi::oykuSayfasi() {
  g_.kazazede = oykuKazazede_;
  std::snprintf(g_.baslik, kSatirBoyu, "Öykü: H-%02d", oykuKazazede_ + 1);
  std::snprintf(g_.satir1, kSatirBoyu, "%d/%d  %s", oykuSira_ + 1, kOykuSayisi,
                oykuYazisi(oykuSira_));
  const bool var = (oyku_[oykuKazazede_] / kOykuDegeri[oykuSira_]) % 2 == 1;
  if (var) {
    satirYaz(g_.satir2, "İşaretli");
    dugmeEkle(Is::Isaretle, "Kaldır");
  } else {
    satirYaz(g_.satir2, "İşaretli değil");
    dugmeEkle(Is::Isaretle, "İşaretle");
  }
  dugmeEkle(Is::OykuSonraki, "Sonraki");
  dugmeEkle(Is::Geri, "Tamam");
}

void KolUnitesi::qrSayfasi() {
  g_.kazazede = qrKazazede_;
  if (qrKazazede_ < 0) {
    satirYaz(g_.baslik, "QR: olay özeti");
  } else {
    std::snprintf(g_.baslik, kSatirBoyu, "QR: H-%02d", qrKazazede_ + 1);
  }
  if (qrUzunluk_ > 0) {
    satirYaz(g_.satir1, "Telefon kamerasıyla okutun");
  } else {
    satirYaz(g_.satir1, "QR hazırlanıyor");
  }
  satirYaz(g_.satir2, "Dakikada bir yenilenir");
  dugmeEkle(Is::QrSonraki, "Sonraki");
  dugmeEkle(Is::Kapat, "Kapat");
}

void KolUnitesi::testSayfasi(uint32_t simdiMs) {
  g_.kazazede = testKazazede_;
  if (degerGeldi_) {
    g_.renk = d_.renk;
    std::snprintf(g_.baslik, kSatirBoyu, "Test: H-%02d %s", testKazazede_ + 1,
                  renkYazisi(d_.renk));
    char nabiz[12];
    char spo2[12];
    char nefes[12];
    sayiYazisi(nabiz, d_.nabiz);
    sayiYazisi(spo2, d_.spo2);
    sayiYazisi(nefes, d_.nefesHizi);
    if (d_.nefesAliyor == Cevap::Hayir) std::snprintf(nefes, sizeof nefes, "YOK");
    std::snprintf(g_.satir1, kSatirBoyu, "Nabız %s  SpO2 %s  Nefes %s", nabiz, spo2, nefes);
    std::snprintf(g_.satir3, kSatirBoyu, "Bileklik %s, solunum %s", durumYazisi(d_.bileklik),
                  durumYazisi(d_.solunum));
  } else {
    std::snprintf(g_.baslik, kSatirBoyu, "Test: H-%02d", testKazazede_ + 1);
    satirYaz(g_.satir1, "Değer bekleniyor");
  }
  const int sn = farkMs(simdiMs, testBasMs_) / 1000;
  if (renkDegistiSn_ >= 0) {
    std::snprintf(g_.satir2, kSatirBoyu, "Süre %d sn, renk %d. sn'de değişti", sn,
                  renkDegistiSn_);
  } else {
    std::snprintf(g_.satir2, kSatirBoyu, "Süre %d sn", sn);
  }
  dugmeEkle(Is::TestSonraki, "Sonraki");
  dugmeEkle(Is::Sifirla, "Sıfırla");
  dugmeEkle(Is::Kapat, "Kapat");
}
