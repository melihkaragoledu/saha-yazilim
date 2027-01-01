// Haberleşme: kitin parçaları arasında giden mesajlar.
//
// Kitte merkez (tablet: hesap, kayıt ve ekran) ve her kazazede için bir bileklik var (nabız,
// düğme; parmak cihazı ona bağlıdır). Bileklikler yalnız merkezle konuşur, birbirleriyle değil.
//
// Kablosuz yöntem: merkezin kurduğu Wi-Fi ağında UDP (bkz. donanim/README.md). Bu dosya
// yöntemden bağımsızdır: mesajı bayt dizisine çevirir, gelen bayt dizisini okur. Bu yüzden
// bilgisayarda test edilir.
//
// Eşleşme (proje kararı): kit hazırlanırken her bilekliğe kitin numarası ve kazazede numarası
// yazılır. Her mesajda kit numarası var; merkez başka kitin mesajını yok sayar. Aynı yerde
// çalışan iki kit böylece karışmaz.
//
// Zaman: bileklikler saat göndermez. Merkez, mesajın geldiği anı okumanın zamanı sayar.
//
// Kaybolan mesaj: herkes saniyede bir gönderir; kaybolanın yerini sonraki alır.
//
// Biçim: her değer bir bayt; sayılarda 255 = yok. Kit numarası ve nabız iki
// bayt (küçük bayt önce; 65535 = yok). Evet/hayır 1 ya da 0. Seçenekler (renk...) sıra
// numarasıyla, kayit.h'deki gibi. Kazazede: kitteki yeri (0 = H01).
//   Başlık, 4 bayt: 0 mesaj türü, 1-2 kit numarası, 3 kazazede
//   Sonra türe göre (gönderen → alan):
//     Bileklik    bileklik → merkez, saniyede bir: temas, kıpırdama, kalite, nabız (2), oksijen
//     Parmak      bileklik → merkez, saniyede bir: parmak cihazının okuması, Bileklik ile aynı
//     Dugme       bileklik → merkez: düğmesine basıldı, tablette bu kazazedenin sayfası açılır
//     YanipSon    merkez → bileklik: bileklik 2 saniye yanıp sönsün (sıradaki kazazede)
//     Durum       merkez → bileklik, saniyede bir: renk, nabız (2), oksijen, nabız var mı, bilek
//                 ve parmak cihazının durumu. Bileklik rengi ve değerleri gösterir
//     Bul         merkez → bileklik: tablette "Bul"a basıldı, bileklik 2 saniye beyaz ile
//                 kendi rengi arasında yanıp sönsün

#pragma once

#include <cstdint>

#include "akis.h"

// Türler 1'den başlar: sıfırlarla dolu bir bayt dizisi geçerli mesaj olmaz.
enum class MesajTuru { Bileklik = 1, Parmak, Dugme, YanipSon, Durum, Bul };

constexpr int kKitBoyu = 10;  // kitteki bileklik: en çok 10 kazazede

constexpr int kMesajBaslikBayt = 4;
constexpr int kMesajEnFazlaBayt = 32;  // en uzun mesaj 11 bayt

// Bir kazazedenin anlık değerleri: bilekliğe ve tabletin ekranına aynısı gider.
struct Degerler {
  Renk renk = Renk::Belirsiz;
  int nabiz = -1;  // dakikadaki nabız; -1 = bilinmiyor
  int spo2 = -1;   // oksijen yüzdesi; -1 = bilinmiyor
  Cevap nabizVar = Cevap::Bilinmiyor;
  SensorDurumu bileklik = SensorDurumu::BagliDegil;
  SensorDurumu parmak = SensorDurumu::BagliDegil;
};

// --- Mesaj yazma. Döner: mesajın bayt uzunluğu. m en az kMesajEnFazlaBayt yer almalı. ---

int bileklikMesaji(int kitNo, int kazazede, const BileklikOkuma& o, uint8_t m[]);
int parmakMesaji(int kitNo, int kazazede, const BileklikOkuma& o, uint8_t m[]);
int dugmeMesaji(int kitNo, int kazazede, uint8_t m[]);
int yanipSonMesaji(int kitNo, int kazazede, uint8_t m[]);
int bulMesaji(int kitNo, int kazazede, uint8_t m[]);
int durumMesaji(int kitNo, int kazazede, const Degerler& d, uint8_t m[]);

// --- Mesaj okuma. Bozuk mesajda false döner. ---

// Başlık: tür biliniyor mu, uzunluk türe uyuyor mu? kazazede: 255 ise -1.
bool baslikOku(const uint8_t m[], int uzunluk, MesajTuru& tur, int& kitNo, int& kazazede);

// Sensör okumaları; zamanMs mesajın geldiği an. Başlık önce baslikOku ile okunmalı.
bool cihazOku(const uint8_t m[], uint32_t zamanMs, BileklikOkuma& o);  // Bileklik ve Parmak
bool durumOku(const uint8_t m[], Degerler& d);
