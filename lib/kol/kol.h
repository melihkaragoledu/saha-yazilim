// Kol ünitesi: personelin kolundaki ekran.
//
// Çantadan gelen ekran bilgisine bakıp ekranda ne yazacağını, hangi düğmelerin olacağını ve
// ne zaman titreşeceğini seçer; personelin bastığı düğmeyi çantaya gidecek mesaja çevirir.
// QR metnini QR resmine (siyah beyaz kareler) çevirir. Ekranı çizmez, titreşim motorunu
// sürmez: donanım gelince bu dosyanın verdiği yazılar, desenler ve QR kareleri çizilir
// (10. adım). Bilgisayarda test edilir; simülatörün personeli de ekranı bunun üzerinden
// okur, düğmelere bunun üzerinden basar.
//
// Kurallar (danışman örnek ekranları 11 Aralık 2026'da uygun buldu):
//   - Eğitimsiz kullanıcı için günlük dil ve büyük düğmeler: bir sayfada en çok 4 düğme,
//     ekranda tek soru. Zemin rengi kazazedenin rengi.
//   - Sayfalar:
//       Bekle  gidilecek kazazede yok; sensörler izliyor. Bilgileri sorulacak kazazede varsa
//              numarası yazar (bilgi.h); sorular merkezin ekranında.
//       Git    "H-03'e git" ve nedeni. O kazazedenin bilekliği yanıp söner.
//       Soru   ziyaret: çantadaki ziyaretin ekranı (akis.h), günlük dille. Yaş sorusundan
//              sonraki ekranlarda "Yaş grubu" düğmesi: yanlış seçilen yaş grubu düzeltilir.
//       Uyari  ziyaret sürerken başka bir kazazede kırmızıya döndü, nabzı durdu ya da
//              kırmızıda nabzı geri geldi (sira.h, acilGit): "Git" ziyareti bırakır
//              (o ana kadar girilenler kayda yazılır), "Kal" ziyarete döner.
//       Menu   kazazedenin numarası ("Kaz. No: H-03") ve olayı, ATT için QR; ziyarette
//              "ziyareti bitir", ziyaret yokken test modu.
//       Oyku   son ziyaretin kazazedesinin olayı: düşme, yanık...
//       Qr     ATT için QR: önce olay özeti, "Sonraki" ile her kazazede. Dakikada bir
//              yenilenir (danışman: dinamik QR). Gizlilik için 5 dakika düğmeye
//              basılmazsa kapanır (öneri).
//       Test   mankende deney: bir kazazedenin anlık değerleri ve rengin kaçıncı saniyede
//              değiştiği.
//   - Titreşim (desenler proje kararı): yeni bir kazazedeye gidilecekse ya da bilgisi
//     alınacaksa bir titreşim; soru
//     kendiliğinden değişince (sensör okuma gönderdi) ya da ziyaret kendiliğinden bitince
//     araları uzun iki kısa titreşim; başka bir kazazede kırmızıya dönünce araları kısa altı
//     kısa titreşim (acil), uyarı ekranda kaldıkça 10 saniyede bir yeniden. Kısa titreşim ve
//     kısa ara daha acil algılanır (Saket ve ark., CSCW 2013, doi 10.1145/2441776.2441946).
//   - Çantadan 5 saniye ekran bilgisi gelmezse "Bağlantı yok" yazar.
//   - QR resmi hazır bir kütüphaneyle yapılır (lib/qr: Project Nayuki, MIT lisansı). Hata
//     düzeltme en az "L": karelerin yaklaşık %7'si bozulsa da okunur (proje kararı: QR az
//     kareli kalsın, ekranda kareler büyük olsun). Aynı boyda daha yüksek düzeltme sığarsa
//     o seçilir.

#pragma once

#include <cstdint>

#include "desen.h"
#include "mesaj.h"
#include "qrcodegen.h"

enum class Sayfa { Bekle, Git, Soru, Uyari, Menu, Oyku, Qr, Test };

// Güçlüden zayıfa değil, zayıftan güçlüye: aynı anda iki titreşim gerekirse güçlüsü seçilir.
enum class Titresim { Yok, IkiKisa, Kisa, Acil };

// Desen: titreşim, ara, titreşim... milisaniye; 0 ile biter.
const int* titresimDeseni(Titresim t);

// Kol ünitesinin titreşim motoru: kol ünitesinin istediği titreşimi desenine göre çalar
// (desen.h). Donanımda sık sık (en az 10 ms'de bir):
//   t = kol.titresimAl(); t Yok değilse motor.baslat(t, simdi);
//   motorun pini = motor.acik(simdi)
// Çalan desen bitmeden yenisi gelirse güçlüsü çalar; aynıysa baştan başlar (proje kararı):
// acil titreşim, araya giren daha zayıf bir titreşimle yarıda kesilmez.
class TitresimMotoru {
 public:
  void baslat(Titresim t, uint32_t simdiMs);
  bool acik(uint32_t simdiMs) const;

 private:
  Titresim calan_ = Titresim::Yok;
  uint32_t basMs_ = 0;
};

constexpr int kDugmeEnFazla = 4;
constexpr int kSatirBoyu = 64;  // bir satırın bayt yeri (Türkçe harfler 2 bayt)
constexpr int kDugmeBoyu = 24;

constexpr int32_t kBaglantiMs = 5000;      // bu süre ekran bilgisi gelmezse "Bağlantı yok"
constexpr int32_t kUyariTekrarMs = 10000;  // uyarı titreşimi bu aralıkla yeniden
constexpr int32_t kQrYenilemeMs = 60000;   // QR dakikada bir yenilenir
constexpr int32_t kQrKapanmaMs = 5 * 60000;  // QR sayfası düğmeye basılmazsa kapanır

// QR resmi: kenar × kenar kare, bit bit (kütüphanenin biçimi).
constexpr int kQrResimBayt = qrcodegen_BUFFER_LEN_MAX;

// yazi'yı QR resmine çevirir. Döner: sığdı mı.
bool qrResmiYap(const char* yazi, uint8_t resim[kQrResimBayt]);

// Ekranda görünenler.
struct Gorunum {
  Sayfa sayfa = Sayfa::Bekle;
  int kazazede = -1;           // sayfanın kazazedesi (0 = H-01); -1 = yok ya da yeni kazazede
  Renk renk = Renk::Belirsiz;  // zemin rengi; Belirsiz = gri, Mor = mor
  char baslik[kSatirBoyu] = {};  // büyük yazı
  char satir1[kSatirBoyu] = {};
  char satir2[kSatirBoyu] = {};
  char satir3[kSatirBoyu] = {};
  int dugmeSayisi = 0;
  char dugme[kDugmeEnFazla][kDugmeBoyu] = {};
};

class KolUnitesi {
 public:
  explicit KolUnitesi(int kitNo);

  // Çantadan gelen mesaj: Ekran, QrParca ya da Degerler. Döner: mesaj işlendi mi; QR
  // parçasında metin tamamlandı mı.
  bool mesajAl(const uint8_t m[], int uzunluk, uint32_t simdiMs);

  // Saniyede bir. Döner: çantaya gidecek mesajın uzunluğu (QR yenileme), yoksa 0.
  // m en az kMesajEnFazlaBayt yer almalı.
  int saniye(uint32_t simdiMs, uint8_t m[]);

  // Personel ekrandaki i. düğmeye bastı (0'dan). Döner: çantaya gidecek mesajın
  // uzunluğu, yoksa 0.
  int dugmeBas(int i, uint32_t simdiMs, uint8_t m[]);

  const Gorunum& gorunum() const { return g_; }
  const EkranBilgisi& bilgi() const { return e_; }  // çantadan gelen son ekran bilgisi
  bool bakilmamis() const { return bakilmamis_; }   // personel "bakılmamış var" dedi

  // Son okumadan beri başlaması gereken titreşim; okununca silinir.
  Titresim titresimAl();

  // QR sayfasında çizilecek metin; QR hazır değilse uzunluk 0.
  const char* qrYazi() const { return qrYazi_; }
  int qrUzunluk() const { return qrUzunluk_; }

  // QR resmi: kenar × kenar kare; QR hazır değilse kenar 0. Ekran her kareyi siyah ya da
  // beyaz çizer; çevresine en az 4 kare genişliğinde beyaz boşluk bırakır (QR standardı).
  int qrKenar() const {
    if (qrUzunluk_ > 0) return qrKenar_;
    return 0;
  }
  bool qrSiyah(int x, int y) const {
    return qrKenar() > 0 && qrcodegen_getModule(qrResim_, x, y);
  }

 private:
  // Personelin düğmeyle yaptığı işler. "Tamam" (olay) "Geri" ile aynı işi yapar.
  enum class Is {
    Menu, Geri, Bakilmamis, Yetiskin, Cocuk, Bebek, YasSor, Bitir, Git, Kal,
    Oyku, Isaretle, OykuSonraki, Qr, QrSonraki, Kapat, Test, TestSonraki, Sifirla
  };

  bool ziyaretSuruyor() const;
  bool uyariVar() const;
  void ekranIzle(const EkranBilgisi& yeni);
  Sayfa hangiSayfa() const;
  int sonrakiBileklik(int kazazede) const;  // kullanımdaki bir sonraki bileklik; -1 = yok
  int girisGonder(Giris g, Yas yas, uint8_t m[]);
  int qrIste(uint32_t simdiMs, uint8_t m[]);
  int testIste(uint32_t simdiMs, uint8_t m[]);
  void titret(Titresim t);
  void dugmeEkle(Is is, const char* yazi);

  // Görünümü baştan yazar; sayfa değişince titreşim burada seçilir.
  void sayfaKur(uint32_t simdiMs);
  void alttakiler();
  void bekleSayfasi();
  void gitSayfasi();
  void soruSayfasi();
  void uyariSayfasi();
  void menuSayfasi();
  void oykuSayfasi();
  void qrSayfasi();
  void testSayfasi(uint32_t simdiMs);

  int kitNo_;
  EkranBilgisi e_;
  bool ekranGeldi_ = false;     // en az bir ekran bilgisi geldi
  uint32_t ekranMs_ = 0;        // son ekran bilgisinin geldiği an
  bool baglantiVar_ = false;
  Gorunum g_;
  Is isler_[kDugmeEnFazla] = {};  // her düğmenin işi

  Sayfa acik_ = Sayfa::Bekle;  // personelin açtığı sayfa: Menu, Oyku, Qr ya da Test; Bekle = yok
  bool bakilmamis_ = false;
  int kalKazazede_ = -1;       // uyarısına "Kal" denen kazazede: bu ziyarette yeniden sorulmaz
  bool cevapVar_ = false;      // personel ziyaretin bir ekranına giriş yaptı, ekran değişmedi
  Ekran cevapEkrani_ = Ekran::Bitti;  // cevaplanan soru
  int sonHedef_ = -2;          // Git sayfasındaki son hedef; -1 yeni kazazede, -2 Git sayfası yok
  int sonBilgi_ = -1;          // bilgisi alınacak son kazazede; -1 = yok
  uint32_t uyariMs_ = 0;       // uyarı titreşiminin son başladığı an
  Titresim titresim_ = Titresim::Yok;

  int oykuKazazede_ = -1;
  int oykuSira_ = 0;               // olay sayfasında gösterilen olay
  uint8_t oyku_[kKitBoyu] = {};    // işaretlenen olaylar (çanta da tutar), değerlerin toplamı

  int qrKazazede_ = -1;            // QR sayfasındaki metin; -1 = olay özeti
  uint32_t qrIstekMs_ = 0;         // QR metninin son istendiği an
  uint32_t qrDugmeMs_ = 0;         // QR sayfasında son düğmeye basılan an
  QrToplayici toplayici_;
  char qrYazi_[kQrEnFazlaBayt + 1] = {};
  int qrUzunluk_ = 0;
  uint8_t qrResim_[kQrResimBayt] = {};
  int qrKenar_ = 0;                // qrYazi_'nın resminin kenarı; 0 = resim yapılamadı

  int testKazazede_ = -1;
  uint32_t testBasMs_ = 0;         // test süresinin başı
  bool degerGeldi_ = false;
  Degerler d_;                     // test edilen kazazedenin son değerleri
  int renkDegistiSn_ = -1;         // rengin son değiştiği saniye (test başından); -1 = değişmedi
};
