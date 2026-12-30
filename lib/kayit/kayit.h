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
// sıra numarasıyla, ör. renk: 0 yeşil, 1 sarı, 2 kırmızı, 3 mor, 4 belirsiz. Zaman 4 bayt
// (küçük bayt önce).
//   Başlık, 39 bayt:
//     0     sürüm (kKayitSurumu)
//     1     yaş grubu seçildi mi
//     2     ziyaret bitti mi
//     3     nabız bir kez "yok" görüldü mü
//     4     yaş grubu
//     5     sıranın bilgileri (akis.h), değerlerin toplamı: 1 son ziyarette nabız yoktu,
//           2 nabız vardı, 4 bilek sorunu görüldü, 8 parmak sorunu görüldü, 16 nabız 15
//           dakikadır yok
//     6     olay (düşme, yanık...; değerlerin toplamı, bkz. akis.h)
//     7     ziyaret rengi
//     8-11  son ziyaretin bittiği an (ms)
//     12    parça sayısı
//     13    konuşabiliyor mu (bilgi.h): 0 sorulmadı, 1 evet, 2 hayır
//     14    bilgiler tamamlandı mı
//     15    kaç kez ertelendi
//     16    kalınan soru
//     17-20 bilgilerin son değiştiği an (ms)
//     21-38 6 soru, her biri 3 bayt: cevabın durumu (0 sorulmadı, 1 yok, 2 bilmiyor,
//           3 seçildi) ve seçilenlerin değerlerinin toplamı (2 bayt; 1, 2, 4, 8...)
//   Parça: dakikaları birbirini izleyen kayıtlar. Bir açılışta dakikalar boşluksuz
//   eklendiği için (kesintide boş kayıt girer) her açılış bir parçadır.
//     0-3   parçanın ilk dakikasının bittiği an (ms); sonrakiler 60'ar saniye arayla
//     4     dakika sayısı
//     sonra her dakika kDakikaBayt bayt:
//       0   nabız
//       1   oksijen
//       2   nabız yok
//       3   renk
// 2 saatlik kayıt (120 dakika) 524 bayt tutar.
// Saklanmayanlar: sensörlerin anlık değerleri (açılışta sensörler yeniden okur) ve
// sürmekte olan dakika (açılışta yeni parça başlar).
//
// QR metinleri: telefon kamerası uygulama olmadan okur ve düz yazı olarak gösterir
// (UTF-8). İki tür:
//   - Olay özeti: en üstte morlar ayrı yazılır: kaç dakikadır yaşam belirtisi yok. START'ta
//     çok yaralı varken sıra önce kırmızılarındır, ekip yeterliyse kalbi durana hemen
//     bakılır; buna ATT karar verir. Altında öncelik sırası, renk renk: kırmızı, belirsiz,
//     sarı, yeşil. Kırmızılarda önce şu an nabzı olmayan, sonra nabzı bir kez
//     durmuş olan gelir; gerisi bileklik numarasıyla. Belirsizin kırmızıdan sonra gelmesi
//     proje kararı (sıradaki kazazede ile aynı).
//     Alerjisi olanın yanında "ALERJİ VAR" yazar.
//   - Kazazede: varsa alerji, QR oluştuğu andaki son değerler (ölçülemediyse cihazın hâli
//     ve son ölçülen), olay (düşme, yanık...),
//     söyledikleri (bilgi.h), takip süresi ve değişim: 30, 20, 10, 5 dakika önceki ve son
//     dakikanın ortalamaları.
// Metin personel bilekliğinde en çok 858 bayt olmalı (QR sürüm 20): personel bilekliğinin 240 piksellik ekranında
// daha uzun metnin kareleri 1 piksele düşer, telefon okuyamaz. Uzun gelirse
// kazazedenin metni kısalır: önce şikâyet, hamilelik ve son yemek, sonra değişim çıkar.
// Merkezin ekranı büyüktür, sınırı 1200 bayt. Testler denetler.
// QR resmini kol ünitesi çizer (10. adım).

#pragma once

#include <cstdint>

#include "akis.h"

// "007-H03". kitNo 1-999; bileklik kazazedeler dizisindeki yer (0 = H01), 0-98.
// Döner: yazının uzunluğu; numara geçersizse ya da yer yetmezse -1.
int kazazedeKodu(int kitNo, int bileklik, char* yazi, int boyut);

// --- Kalıcı bellek ---

// 1: değerler bitlerle sıkıştırılıyordu; 2: bilinç vardı; 3: göz maskesi vardı;
// 4: göz tepkisi vardı; 5: nefes vardı; 6: bilgiler (alerji, hastalık...) yoktu.
constexpr uint8_t kKayitSurumu = 7;
constexpr int kBilgiBayt = 8 + 3 * kSoruSayisi;
constexpr int kBaslikBayt = 13 + kBilgiBayt;
constexpr int kParcaBaslikBayt = 5;
constexpr int kDakikaBayt = 4;
// En kötü durumda her dakika ayrı parçadır.
constexpr int kKayitEnFazlaBayt = kBaslikBayt + Gecmis::kKapasite * (kParcaBaslikBayt + kDakikaBayt);

void dakikaPaketle(const DakikaKaydi& d, uint8_t p[kDakikaBayt]);
DakikaKaydi dakikaCoz(const uint8_t p[kDakikaBayt], uint32_t bitisMs);

// Döner: yazılan bayt; yer yetmezse -1.
// bilgiVar false ise bilgiler (alerji, hastalık...) boş yazılır.
int kazazedePaketle(const Kazazede& k, uint8_t* veri, int boyut, bool bilgiVar = true);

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
// Saat: merkezin saati her açılışta sıfırdan başlar; gerçek saat (RTC) yok. Kapalı kalınan
// süre bilinemediği için yüklerken kayıttaki zamanlar kaydırılır: kaydın yazıldığı an,
// yüklemenin anı olur; dakika kayıtları kaldığı yerden sürer (proje kararı).
constexpr uint8_t kDosyaSurumu = 1;
constexpr int kDosyaAdiEnFazla = 64;  // sonuna ".yeni" eklenmiş hâli de sığmalı

// simdiMs: kaydın yazıldığı an. bilgiVar false: bilgiler yazılmaz (arşiv: kişisel sağlık
// bilgisi olay bitince saklanmaz, proje kararı). Döner: dosya yazıldı mı.
bool kitKaydet(const Kazazede kit[], int adet, int kitNo, uint32_t simdiMs, const char* dosya,
               bool bilgiVar = true);

// Kayıtları kit'e yükler; kit'in dakika kayıtları boş olmalı (çanta yeni açıldı). simdiMs:
// yüklemenin anı (yeni saatle). Dosya yoksa, bozuksa, başka kitinse, kazazede sayısı
// farklıysa ya da kit boş değilse false döner, kit'e dokunmaz.
bool kitYukle(Kazazede kit[], int adet, int kitNo, uint32_t simdiMs, const char* dosya);

// Yeni olay başlarken eski olayın kaydı silinmez, arşiv dosyasına yazılır (kitKaydet ile).
// Gerçek saat olmadığı için dosya adında tarih yok, sıra numarası var: olay_001.bin,
// olay_002.bin... Bu, henüz olmayan ilk adı ad'a yazar. Döner: ad bulundu mu (999'a kadar).
constexpr int kArsivEnFazla = 999;
bool arsivAdiBul(char ad[kDosyaAdiEnFazla]);

// Merkezin "Eski olaylar" sayfası arşivi bunlarla okur; dosyalar değişmez.
// Arşivdeki olayların numaralarını yazar, en yeni (en büyük numara) önce. Döner: sayısı.
int arsivListele(int no[kArsivEnFazla]);
// Olayı kit'e yükler (kit'teki eski bilgiler silinir). Kaydın yazıldığı an simdiMs olur.
// Dosya yoksa, bozuksa ya da başka kitinse false döner.
bool arsivOku(int no, Kazazede kit[], int adet, int kitNo, uint32_t simdiMs);
// Kazazedenin bilinen son dakikasının sırası (Gecmis::kayit); yoksa -1. Yeni olaydan önce
// bileklikler çıkarılır: sondaki rengi belirsiz dakikalar atlanır.
int sonDakika(const Kazazede& k);
// O dakikanın rengi; dakika yoksa son ziyaretteki renk.
Renk sonRenk(const Kazazede& k);

// --- QR metinleri ---

// Bir olay özetinde en fazla bu kadar kazazede olabilir.
constexpr int kOzetEnFazla = 32;

// Kitin kazazedeleri bileklik sırasıyla verilir; kullanılmayan bileklikler yazılmaz.
// Döner: yazının bayt uzunluğu ('\0' hariç); yer yetmezse -1.
int olayOzeti(const Kazazede kazazedeler[], int adet, int kitNo, uint32_t simdiMs, char* yazi,
              int boyut);

// Bir kazazedenin QR metni. Değişim son kGrafikDakika dakikanın; merkezdeki grafik de öyle.
constexpr int kGrafikDakika = 30;
constexpr int kQrKucuk = 858;   // personel bilekliğinin ekranına sığan en uzun metin (bayt)
constexpr int kQrBuyuk = 1200;  // merkezin ekranında
int kazazedeMetni(const Kazazede& k, int kitNo, int bileklik, uint32_t simdiMs, char* yazi,
                  int boyut, int enFazla = kQrKucuk);
