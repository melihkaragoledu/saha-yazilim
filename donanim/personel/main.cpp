// Personel bilekliği (XIAO ESP32S3): eski tasarımdaki "kol ünitesi". Bağlantılar ve ağ
// donanim/README.md'de.
//
// Ne yapar:
//   - Merkezden gelen ekran bilgisini, QR parçalarını ve test değerlerini kol ünitesinin
//     koduna (lib/kol/kol.h) verir. O kod ekranda ne yazacağını, hangi seçeneklerin olacağını
//     ve ne zaman titreşeceğini seçer. Bu dosya yalnız ekrana çizer, motoru sürer ve düğmeyi
//     okur.
//   - Tek düğme (proje kararı): kısa basınca sıradaki seçenek seçilir, uzun basınca (en az
//     0,8 saniye) seçili seçenek yapılır ve motor kısa titrer. Seçenekler değişince seçim
//     ilk seçeneğe döner. Seçenekler son 1 saniyede değiştiyse uzun basış yok sayılır:
//     personel eski sayfadaki bir seçeneği istemiş olabilir.
//   - Ekran: üstte başlık (zemin sayfanın kazazedesinin rengi), altında 3 satır, en altta
//     2 × 2 seçenek; seçili seçenek beyaz. QR sayfasında QR ekranın üstünü kaplar, altta
//     bir satır: QR'ın başlığı ve köşeli ayraç içinde seçili seçenek.
//   - Bu bileklikte nabız sensörü, ADS1115 ve kanül jakı yok; LED'ler kullanılmaz.

#include <Arduino.h>

#include <cstdio>
#include <cstring>

#include "ag.h"
#include "ayar.h"
#include "bileklik_donanimi.h"
#include "kol.h"

namespace {

KolUnitesi kol(kKitNo);
TitresimMotoru titresim;

int secili = 0;            // seçili seçenek (kol ünitesinin düğmesi)
Gorunum onceki;            // seçenekler değişti mi diye bakmak için
uint32_t secenekMs = 0;    // seçeneklerin en son değiştiği an
bool qrGorunuyor = false;  // ekranda QR var
char cizilenQr[kQrEnFazlaBayt + 1] = {};  // ekrandaki QR'ın metni
uint32_t saniyeMs = 0;
bool basildi = false;      // en az bir kez uzun basıldı
uint32_t basisMs = 0;      // en son uzun basılan an

const int kBasisTitresimi[] = {100, 0};  // uzun basış kabul edildi: 0,1 saniye titrer

constexpr int kQrAlani = 216;  // QR ekranın üstündeki 240 × 216 piksele çizilir

uint8_t mesaj[kMesajEnFazlaBayt];

void mesajlariAl(uint32_t simdi) {
  uint8_t m[kMesajEnFazlaBayt];
  for (;;) {
    const int n = gelenMesaj(m);
    if (n == 0) return;
    kol.mesajAl(m, n, simdi);  // başka kitin ya da bilekliklerin mesajını kendisi atar
  }
}

void saniyedeBir(uint32_t simdi) {
  if (simdi - saniyeMs < 1000) return;
  saniyeMs = simdi;
  merkezeGonder(mesaj, kol.saniye(simdi, mesaj));  // QR yenileme isteği olabilir
}

// Seçenekler değiştiyse (yeni sayfa ya da yeni soru) seçim ilk seçeneğe döner.
void secimiDenetle(uint32_t simdi) {
  const Gorunum& g = kol.gorunum();
  bool degisti = g.sayfa != onceki.sayfa || g.dugmeSayisi != onceki.dugmeSayisi;
  for (int i = 0; i < g.dugmeSayisi; ++i) {
    if (std::strcmp(g.dugme[i], onceki.dugme[i]) != 0) degisti = true;
  }
  if (degisti) {
    secili = 0;
    secenekMs = simdi;
  }
  onceki = g;
}

void dugmeyeBak(uint32_t simdi) {
  const Basis b = dugmeBasisi(simdi);
  const int sayi = kol.gorunum().dugmeSayisi;
  if (sayi == 0) return;
  if (b == Basis::Kisa) secili = (secili + 1) % sayi;
  if (b == Basis::Uzun && simdi - secenekMs >= 1000) {
    merkezeGonder(mesaj, kol.dugmeBas(secili, simdi, mesaj));
    basildi = true;
    basisMs = simdi;
  }
}

void motoruSur(uint32_t simdi) {
  const Titresim t = kol.titresimAl();
  if (t != Titresim::Yok) titresim.baslat(t, simdi);
  const bool basis =
      basildi && desenAcik(kBasisTitresimi, static_cast<int32_t>(simdi - basisMs));
  motor(titresim.acik(simdi) || basis);
}

// Seçenekler: 2 × 2 kutu, okuma sırasıyla (sol üst, sağ üst, sol alt, sağ alt).
void secenekleriCiz(const Gorunum& g) {
  for (int i = 0; i < kDugmeEnFazla; ++i) {
    const Kutu k{(i % 2) * 120 + 2, 144 + (i / 2) * 48 + 2, 116, 44};
    if (i >= g.dugmeSayisi) {
      kutuYaz(4 + i, k, ST77XX_BLACK, ST77XX_BLACK, 14, true, true, "");
    } else if (i == secili) {
      kutuYaz(4 + i, k, ST77XX_WHITE, ST77XX_BLACK, 14, true, true, g.dugme[i]);
    } else {
      kutuYaz(4 + i, k, 0x39E7, ST77XX_WHITE, 14, true, true, g.dugme[i]);  // koyu gri
    }
  }
}

void sayfayiCiz(const Gorunum& g) {
  kutuYaz(0, {0, 0, kEkranEn, 48}, ekranRengi(g.renk), zemindeYazi(g.renk), 18, true, true,
          g.baslik);
  kutuYaz(1, {0, 48, kEkranEn, 32}, ST77XX_BLACK, ST77XX_WHITE, 14, false, false, g.satir1);
  kutuYaz(2, {0, 80, kEkranEn, 32}, ST77XX_BLACK, ST77XX_WHITE, 14, false, false, g.satir2);
  kutuYaz(3, {0, 112, kEkranEn, 32}, ST77XX_BLACK, ST77XX_WHITE, 14, false, false, g.satir3);
  secenekleriCiz(g);
}

void qruCiz(const Gorunum& g) {
  // QR yalnız metni değişince çizilir (dakikada bir ya da başka kazazedeye geçince).
  if (std::strcmp(cizilenQr, kol.qrYazi()) != 0) {
    std::snprintf(cizilenQr, sizeof cizilenQr, "%s", kol.qrYazi());
    const int kenar = kol.qrKenar();
    const int kare = kQrAlani / (kenar + 8);  // bir karenin pikseli; çevrede 4 kare boşluk
    const int x0 = (kEkranEn - kare * kenar) / 2;
    const int y0 = (kQrAlani - kare * kenar) / 2;
    ekran.fillRect(0, 0, kEkranEn, kQrAlani, ST77XX_WHITE);
    for (int y = 0; y < kenar; ++y) {
      for (int x = 0; x < kenar; ++x) {
        if (kol.qrSiyah(x, y)) ekran.fillRect(x0 + x * kare, y0 + y * kare, kare, kare, 0);
      }
    }
  }
  char s[96];
  if (g.dugmeSayisi > 0) {
    std::snprintf(s, sizeof s, "%s   [%s]", g.baslik, g.dugme[secili]);
  } else {
    std::snprintf(s, sizeof s, "%s", g.baslik);
  }
  kutuYaz(8, {0, kQrAlani, kEkranEn, kEkranEn - kQrAlani}, ST77XX_BLACK, ST77XX_WHITE, 14, true,
          true, s);
}

void ekraniCiz() {
  const Gorunum& g = kol.gorunum();
  const bool qr = g.sayfa == Sayfa::Qr && kol.qrKenar() > 0;
  if (qr != qrGorunuyor) {  // QR'a geçildi ya da QR'dan çıkıldı: ekran baştan çizilir
    ekraniTemizle(ST77XX_BLACK);
    cizilenQr[0] = '\0';
    qrGorunuyor = qr;
  }
  if (qr) {
    qruCiz(g);
  } else {
    sayfayiCiz(g);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  bileklikBaslat();
  agiBaslat();
}

void loop() {
  const uint32_t simdi = millis();
  mesajlariAl(simdi);
  saniyedeBir(simdi);
  secimiDenetle(simdi);
  dugmeyeBak(simdi);
  secimiDenetle(simdi);  // basılan seçenek sayfayı değiştirmiş olabilir
  motoruSur(simdi);
  ekraniCiz();
}
