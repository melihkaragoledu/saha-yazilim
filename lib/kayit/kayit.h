// Kayıt ve QR: kazazedenin kodu, kalıcı bellek biçimi ve ATT'nin okutacağı QR metinleri.
//
// Kazazede kodu: kit numarası ve bileklik, ör. "007-H03". Kızılay'da yaklaşık 100 kit
// olacağı için kit numarası üç hanelidir (proje kararı). Aynı yerde çalışan iki kitin
// kazazedeleri karışmaz. Kodda kişisel bilgi yok: kayıt anonimdir.
//
// Kalıcı bellek: çanta ünitesi her kazazedenin kaydını kalıcı belleğe yazar (proje
// kararı); çanta kapanıp açılınca geri okur. Dosyaya yazan kod aşağıda (kitKaydet).
// Biçim: her değer bir bayt. Sayılarda 255 = yok ya da bilinmiyor; 254'ten büyük değer
// 254'te kesilir. Evet/hayır: 1 ya da 0. Seçenekler (yaş grubu, renk...) triyaj.h'deki
// sıra numarasıyla, ör. renk: 0 yeşil, 1 sarı, 2 kırmızı, 3 belirsiz. Zaman 4 bayt
// (küçük bayt önce).
//   Başlık, 16 bayt:
//     0     sürüm (kKayitSurumu)
//     1     yaş grubu seçildi mi
//     2     ziyaret bitti mi
//     3     nefes yok görüldü mü
//     4     maske yok mu
//     5     yaş grubu
//     6     komutaya uyuyor mu
//     7     AVPU
//     8     olay öyküsü (öykü değerlerinin toplamı, bkz. akis.h)
//     9     ziyaret rengi
//     10    ziyaretteki kritik değer uyarısı
//     11-14 son ziyaretin bittiği an (ms)
//     15    parça sayısı
//   Parça: dakikaları birbirini izleyen kayıtlar. Bir açılışta dakikalar boşluksuz
//   eklendiği için (kesintide boş kayıt girer) her açılış bir parçadır.
//     0-3   parçanın ilk dakikasının bittiği an (ms); sonrakiler 60'ar saniye arayla
//     4     dakika sayısı
//     sonra her dakika kDakikaBayt bayt:
//       0   nefes
//       1   nabız
//       2   oksijen
//       3   göz ölçümü
//       4   hareket görülen göz ölçümü
//       5   maske sıcaklığının yarısı, onda bir °C (0,2 °C adımla, 0-50,8 °C)
//       6   nefes yok
//       7   nabız yok
//       8   renk
// 2 saatlik kayıt (120 dakika) 1101 bayt tutar.
// Saklanmayanlar: sensörlerin anlık değerleri (açılışta sensörler yeniden okur) ve
// sürmekte olan dakika (açılışta yeni parça başlar).
//
// QR metinleri: telefon kamerası uygulama olmadan okur ve düz yazı olarak gösterir
// (UTF-8). İki tür:
//   - Olay özeti: kitteki kazazedeler ATT'nin gideceği sırayla, birer satır: kırmızı,
//     belirsiz, sarı, yeşil; aynı renkte kritik değer uyarısı olan önce, sonra bileklik
//     numarası. START'ta önce kırmızılar taşınır; belirsizin kırmızıdan sonra gelmesi ve
//     kritik değerin öne alınması proje kararı (sıradaki kazazede ile aynı).
//   - Kazazede: son değerler, bilinç, göz, maske sıcaklığı, öykü, sensör sorunları ve son
//     30 dakikanın yazıyla çizilmiş grafiği (▁▂▃▄▅▆▇█). Grafik, telefonda uygulama
//     olmadan görülebilsin diye yazıyla; gerçek telefonda denenecek.
// QR resmini kol ünitesi çizer (10. adım).

#pragma once

#include <cstdint>

#include "akis.h"

// "007-H03". kitNo 1-999; bileklik kazazedeler dizisindeki yer (0 = H01), 0-98.
// Döner: yazının uzunluğu; numara geçersizse ya da yer yetmezse -1.
int kazazedeKodu(int kitNo, int bileklik, char* yazi, int boyut);

// --- Kalıcı bellek ---

constexpr uint8_t kKayitSurumu = 2;  // 1: değerler bitlerle sıkıştırılıyordu
constexpr int kBaslikBayt = 16;
constexpr int kParcaBaslikBayt = 5;
constexpr int kDakikaBayt = 9;
// En kötü durumda her dakika ayrı parçadır.
constexpr int kKayitEnFazlaBayt = kBaslikBayt + Gecmis::kKapasite * (kParcaBaslikBayt + kDakikaBayt);

void dakikaPaketle(const DakikaKaydi& d, uint8_t p[kDakikaBayt]);
DakikaKaydi dakikaCoz(const uint8_t p[kDakikaBayt], uint32_t bitisMs);

// Döner: yazılan bayt; yer yetmezse -1.
int kazazedePaketle(const Kazazede& k, uint8_t* veri, int boyut);

// Kaydı k'ye geri yükler. k'nin dakika kaydı boş olmalı (ör. yeni açılmış çanta).
// Veri bozuksa ya da sürüm farklıysa false döner ve k'ye dokunmaz.
// kaydirMs kayıttaki bütün zamanlara eklenir (son ziyaret, dakikalar); bkz. kitYukle.
bool kazazedeCoz(const uint8_t* veri, int uzunluk, Kazazede& k, uint32_t kaydirMs = 0);

// --- Kalıcı bellekteki dosya ---
//
// Kitin bütün kayıtları tek dosyada. Çanta ünitesi dakikada bir yazar, açılınca okur.
//   0     dosya sürümü (kDosyaSurumu)
//   1-2   kit numarası (küçük bayt önce)
//   3     kazazede sayısı
//   4-7   kaydın yazıldığı an (ms, küçük bayt önce)
//   her kazazede: 2 bayt uzunluk (küçük bayt önce), sonra kaydı (kazazedePaketle)
//   son 2 bayt: önceki bütün baytların toplamı (65536'ya bölümünden kalan, küçük bayt
//   önce). Dosya yarım kaldıysa ya da bir baytı bozulduysa toplam tutmaz, yüklenmez.
// Yazarken önce "<dosya>.yeni" yazılır, bitince eski dosyanın yerine konur: elektrik yazma
// sırasında kesilirse eski dosya bozulmaz. Okurken önce sağlam bir ".yeni" dosyasına
// bakılır (eski dosya silinmiş ama yenisi yerine konamamışsa en yeni kayıt odur), sonra
// dosyanın kendisine.
// C'nin standart dosya işlevleri (fopen) kullanılır: bilgisayarda diske yazar; ESP32'de
// LittleFS bağlanınca kalıcı belleğe yazar (ör. "/littlefs/kit.bin"; donanımda denenecek).
//
// Saat: çanta ünitesinin saati her açılışta sıfırdan başlar; gerçek saat (RTC) yok. Kapalı
// kalınan süre bilinemediği için yüklerken kayıttaki zamanlar kaydırılır: kaydın yazıldığı
// an, yüklemenin anı olur (proje kararı). Yani kapalı kalınan süre sayılmaz; ör. bilinç
// sorusu, kapanmadan önce kalan süre kadar sonra sorulur.
constexpr uint8_t kDosyaSurumu = 1;
constexpr int kDosyaAdiEnFazla = 64;  // sonuna ".yeni" eklenmiş hâli de sığmalı

// simdiMs: kaydın yazıldığı an. Döner: dosya yazıldı mı.
bool kitKaydet(const Kazazede kit[], int adet, int kitNo, uint32_t simdiMs, const char* dosya);

// Kayıtları kit'e yükler; kit'in dakika kayıtları boş olmalı (çanta yeni açıldı). simdiMs:
// yüklemenin anı (yeni saatle). Dosya yoksa, bozuksa, başka kitinse, kazazede sayısı
// farklıysa ya da kit boş değilse false döner, kit'e dokunmaz.
bool kitYukle(Kazazede kit[], int adet, int kitNo, uint32_t simdiMs, const char* dosya);

// --- QR metinleri ---

// Bir olay özetinde en fazla bu kadar kazazede olabilir.
constexpr int kOzetEnFazla = 32;

// Kitin kazazedeleri bileklik sırasıyla verilir; kullanılmayan bileklikler yazılmaz.
// Döner: yazının bayt uzunluğu ('\0' hariç); yer yetmezse -1.
int olayOzeti(const Kazazede kazazedeler[], int adet, int kitNo, uint32_t simdiMs, char* yazi,
              int boyut);

// Bir kazazedenin QR metni. Grafikte son kGrafikDakika dakika gösterilir.
constexpr int kGrafikDakika = 30;
constexpr int kGozDakika = 10;  // göz özeti son 10 dakikadan
int kazazedeMetni(const Kazazede& k, int kitNo, int bileklik, uint32_t simdiMs, char* yazi,
                  int boyut);
