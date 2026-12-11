// Haberleşme: kitin parçaları arasında giden mesajlar.
//
// Kitte çanta ünitesi (motor ve kayıt burada çalışır), kol ünitesi (personelin ekranı), göz
// modülü (personelin elinde, göz tepkisini ölçer) ve her kazazede için bileklik (nabız,
// oksijen, düğme), solunum sensörü ve göz maskesi var. Hepsi yalnız çanta ünitesiyle
// konuşur; birbirleriyle konuşmazlar.
//
// Kablosuz yöntem (malzeme listesindeki sistem): merkezin kurduğu Wi-Fi ağında UDP (bkz.
// donanim/README.md). Bir mesaj en çok 250 bayt (eski öneri ESP-NOW'un sınırı; kalabilir).
// Bu dosya yöntemden bağımsızdır: mesajı bayt dizisine çevirir, gelen bayt dizisini okur.
// Bu yüzden bilgisayarda test edilir.
//
// Eşleşme (proje kararı): kit hazırlanırken her cihaza kitin numarası, sensörlere bir de
// kazazede numarası yazılır. Bir kazazedenin bilekliği, solunum sensörü ve maskesi aynı
// numarayı taşır (ör. H03'ün üçü de 3. kazazede). Her mesajda kit numarası var; çanta başka
// kitin mesajını yok sayar. Aynı yerde çalışan iki kit böylece karışmaz.
//
// Zaman: cihazlar saat göndermez. Çanta, mesajın geldiği anı okumanın zamanı sayar.
//
// Kaybolan ya da iki kez gelen mesaj:
//   - Sensörler saniyede bir gönderir; kaybolan bir okumanın yerini sonraki alır. İki kez
//     gelen nefes, solunum sensörünün 0,6 saniye kuralıyla tek nefes sayılır.
//   - Personelin girişi hangi ekrana verildiğini de taşır. Ekran değiştiyse çanta girişi
//     yok sayar: iki kez gelen "maske yok" sıradaki ekranı geçmez.
//   - İki kez gelen göz sonucu aynı ölçümü iki kez yazar; sonuç değişmez.
//
// Biçim: her değer bir bayt; sayılarda 255 = yok. Kit numarası, nabız, sıcaklık ve kalan
// süre iki bayt (küçük bayt önce; 65535 = yok). Evet/hayır 1 ya da 0. Seçenekler (renk,
// ekran...) sıra numarasıyla, kayit.h'deki gibi. Kazazede: kitteki yeri (0 = H01).
//   Başlık, 4 bayt: 0 mesaj türü, 1-2 kit numarası, 3 kazazede (255 = yok)
//   Sonra türe göre (gönderen → alan):
//     Bileklik    bileklik → çanta, saniyede bir: temas, kıpırdama, kalite, nabız (2), oksijen
//     Solunum     solunum sensörü → çanta, saniyede bir ve her nefeste: takılı, nefes
//     Maske       maske → çanta, saniyede bir: takılı, göz (255 = ölçüm bitmedi), sıcaklık (2)
//     Dugme       bileklik → çanta: personel bilekliğin düğmesine bastı, ziyaret başlar
//     Giris       kol → çanta: cevaplanan ekran, giriş, yaş grubu (yalnız Tur girişinde okunur)
//     Goz         göz modülü → çanta: göz tepkisi. Kazazede 255: modül kimin gözünü ölçtüğünü
//                 bilmez; çanta sonucu sürmekte olan ziyarete yazar.
//     Oyku        kol → çanta: öykü, var mı
//     Bakilmamis  kol → çanta: bakılmamış kazazede var mı (kazazede 255)
//     QrIste      kol → çanta: QR metni iste (kazazede 255 = olay özeti)
//     Ekran       çanta → kol, saniyede bir: sıradaki kazazede, açık ziyaret ve kullanımdaki
//                 bileklikler (EkranBilgisi)
//     QrParca     çanta → kol: QR metninin bir parçası: metin no, parça no, parça sayısı, yazı
//     YanipSon    çanta → bileklik: bileklik 2 saniye yanıp sönsün (sıradaki kazazede)
//     TestIste    kol → çanta: test modunda bu kazazedenin değerlerini gönder (255 = test bitti)
//     Degerler    çanta → kol, test modunda saniyede bir: renk, nabız (2), oksijen, nefes hızı,
//                 nefes alıyor mu, bilekliğin ve solunum sensörünün durumu
//     Durum       çanta → bileklik, saniyede bir, kullanımdaki her bilekliğe: Degerler'deki
//                 değerler ve ziyaret sürüyor mu. Bileklik rengi ve değerleri gösterir.

#pragma once

#include <cstdint>

#include "akis.h"
#include "sira.h"

// Türler 1'den başlar: sıfırlarla dolu bir bayt dizisi geçerli mesaj olmaz.
enum class MesajTuru {
  Bileklik = 1,
  Solunum,
  Maske,
  Dugme,
  Giris,
  Oyku,
  Bakilmamis,
  QrIste,
  Ekran,
  QrParca,
  YanipSon,
  TestIste,
  Degerler,
  Goz,
  Durum
};

constexpr int kKitBoyu = 10;  // kitteki bileklik: en çok 10 kazazede

constexpr int kMesajBaslikBayt = 4;
constexpr int kMesajEnFazlaBayt = 250;  // ESP-NOW'un sınırı

// QR metni parça parça gider: bir parçada en çok 200 bayt yazı.
constexpr int kQrParcaBaslikBayt = kMesajBaslikBayt + 3;
constexpr int kQrParcaYazi = 200;
constexpr int kQrEnFazlaParca = 8;
constexpr int kQrEnFazlaBayt = kQrEnFazlaParca * kQrParcaYazi;  // 1600; en uzun metin ~810

// Personelin kol ünitesinden girişi.
enum class Giris { Tur, MaskeYok, Atla };

// Kol ünitesinin gösterdikleri; çanta saniyede bir gönderir.
struct EkranBilgisi {
  bool siraVar = false;            // gidilecek kazazede var
  int siraKazazede = -1;           // sıradaki kazazede; -1 = yeni kazazede (boş bileklik tak)
  Sebep sebep = Sebep::Goz;        // neden gidilecek
  Renk siraRenk = Renk::Belirsiz;  // sıradaki kazazedenin rengi
  int ziyaretKazazede = -1;        // ziyaret edilen kazazede; -1 = ziyaret yok
  Ekran ekran = Ekran::Bitti;      // ziyaretin ekranı
  Karar karar{Renk::Belirsiz, Adim::Hicbiri};  // ziyaretin kararı
  int kalanSn = -1;  // sıradaki göz ölçme zamanına kalan saniye; -1 = yok
  int kullanilan = 0;  // kullanımdaki bileklikler: değerlerinin toplamı, 1 = H01, 2 = H02, 4 = H03...
};

// Test modunda bir kazazedenin anlık değerleri (mankende deney için); çanta saniyede bir gönderir.
struct Degerler {
  Renk renk = Renk::Belirsiz;
  int nabiz = -1;      // dakikadaki nabız; -1 = bilinmiyor
  int spo2 = -1;       // oksijen yüzdesi; -1 = bilinmiyor
  int nefesHizi = -1;  // dakikadaki nefes; -1 = henüz yok
  Cevap nefesAliyor = Cevap::Bilinmiyor;
  SensorDurumu bileklik = SensorDurumu::BagliDegil;
  SensorDurumu solunum = SensorDurumu::BagliDegil;
};

// --- Mesaj yazma. Döner: mesajın bayt uzunluğu. m en az kMesajEnFazlaBayt yer almalı. ---

int bileklikMesaji(int kitNo, int kazazede, const BileklikOkuma& o, uint8_t m[]);
int solunumMesaji(int kitNo, int kazazede, const KanulOkuma& o, uint8_t m[]);
int maskeMesaji(int kitNo, int kazazede, const MaskeOkuma& o, uint8_t m[]);
int dugmeMesaji(int kitNo, int kazazede, uint8_t m[]);
int girisMesaji(int kitNo, int kazazede, Ekran ekran, Giris g, Yas yas, uint8_t m[]);
int oykuMesaji(int kitNo, int kazazede, Oyku o, bool var, uint8_t m[]);
int bakilmamisMesaji(int kitNo, bool var, uint8_t m[]);
int qrIsteMesaji(int kitNo, int kazazede, uint8_t m[]);  // kazazede -1 = olay özeti
int ekranMesaji(int kitNo, const EkranBilgisi& e, uint8_t m[]);
int yanipSonMesaji(int kitNo, int kazazede, uint8_t m[]);
int testIsteMesaji(int kitNo, int kazazede, uint8_t m[]);  // kazazede -1 = test bitti
int degerMesaji(int kitNo, int kazazede, const Degerler& d, uint8_t m[]);
int gozMesaji(int kitNo, GozTepkisi g, uint8_t m[]);
int durumMesaji(int kitNo, int kazazede, const Degerler& d, bool ziyarette, uint8_t m[]);

// Uzunluğu uzunluk bayt olan bir QR metni kaç parçada gider.
int qrParcaSayisi(int uzunluk);
// Metnin parca. parçası (0'dan başlar). metinNo her yeni metinde bir artar (0-255);
// kol ünitesi farklı metinlerin parçalarını karıştırmaz. Parça yoksa 0 döner.
int qrParcaMesaji(int kitNo, int kazazede, int metinNo, const char yazi[], int uzunluk,
                  int parca, uint8_t m[]);

// --- Mesaj okuma. Bozuk mesajda false döner. ---

// Başlık: tür biliniyor mu, uzunluk türe uyuyor mu? kazazede: 255 ise -1.
bool baslikOku(const uint8_t m[], int uzunluk, MesajTuru& tur, int& kitNo, int& kazazede);

// Sensör okumaları; zamanMs mesajın geldiği an. Başlık önce baslikOku ile okunmalı.
bool bileklikOku(const uint8_t m[], uint32_t zamanMs, BileklikOkuma& o);
bool solunumOku(const uint8_t m[], uint32_t zamanMs, KanulOkuma& o);
bool maskeOku(const uint8_t m[], uint32_t zamanMs, MaskeOkuma& o);
bool girisOku(const uint8_t m[], Ekran& ekran, Giris& g, Yas& yas);
bool oykuOku(const uint8_t m[], Oyku& o, bool& var);
bool bakilmamisOku(const uint8_t m[], bool& var);
bool ekranOku(const uint8_t m[], EkranBilgisi& e);
bool degerOku(const uint8_t m[], Degerler& d);
bool gozOku(const uint8_t m[], GozTepkisi& g);
bool durumOku(const uint8_t m[], Degerler& d, bool& ziyarette);

// Kol ünitesi QR parçalarını burada birleştirir.
struct QrToplayici {
  int kazazede = -1;    // -1 = olay özeti
  int metinNo = -1;     // toplanan metnin numarası; -1 = henüz parça gelmedi
  int parcaSayisi = 0;
  bool geldi[kQrEnFazlaParca] = {};
  int uzunluk = 0;      // metin tamamlanınca uzunluğu
  char yazi[kQrEnFazlaBayt + 1] = {};  // yeni metinde sıfırlanır, sonu hep '\0' kalır
};

// Gelen QR parçasını ekler. Yeni bir metnin parçası gelirse eski parçalar silinir.
// Döner: metin tamamlandı mı (o zaman q.yazi ve q.uzunluk hazır).
bool qrParcaEkle(QrToplayici& q, const uint8_t m[], int uzunluk, int kitNo);
