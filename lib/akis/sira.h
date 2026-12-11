// Sıradaki kazazede: personelin hangi kazazedeye gideceği.
//
// Çanta ünitesi kitteki kazazedelere bakıp gidilmesi gerekenleri sıraya koyar; kol
// ünitesi ilkini gösterir ("H-03'e git") ve titreşir. Ekran çizmez; bilgisayarda test
// edilir.
//
// Sebepler, önem sırasıyla:
//   1. Kötüleşti: rengi son ziyaretten beri kötüleşti (yeşilden sarıya ya da kırmızıya;
//      sarıdan, belirsizden ya da mordan kırmızıya) ya da mor oldu. Mordan kırmızıya dönüş
//      iyileşmedir ama acildir: yaşam belirtisi geri geldi. Mor olan kazazedede de personel
//      gözü yeniden ölçer; mor bir önceki ziyaretin göz ölçümüyle verilmiş olabilir.
//   2. İlk bakış: sensörleri takılı ama ilk ziyareti bitmedi.
//   3. Yeni kazazede: personel bakılmamış kazazede olduğunu söyledi ve boş bileklik var.
//   4. Sensör: bileklik ya da solunum sensörü yerinde değil, kayıp ya da hiç takılmadı;
//      ya da maske yüzden çıktı. Sensör yerinde değilken kötüleşme görülemez.
//   5. Göz: göz tepkisini yeniden ölçme zamanı geldi. Kırmızıda ve belirsizde 5, sarıda
//      ve yeşilde 15 dakikada bir. Morda yok: sensörler takılı kalır, belirti dönerse renk
//      kırmızıya döner ve kazazede 1. sebeple öne çıkar.
// Aynı sebepte önce kırmızı, sonra belirsiz, sarı, yeşil, mor. Gözde aynı renkte en çok
// geciken önce. Sonra bileklik numarası (H-01 önce). Bir kazazede listede bir kez,
// en önemli sebebiyle yer alır. Ziyaret her sebepte aynıdır: göz ölçülür, sensörler
// kontrol edilir; ziyaret bitince sebep kalkar.
//
// Kaynaklar ve kararlar:
//   - START'ta öncelikler herkes değerlendirildikten sonra belirlenir, sonra herkes
//     yeniden kontrol edilir (San Mateo İtfaiyesi, "Triage Step by Step"): yeni
//     kazazede göz ölçümünden önce gelir.
//   - Triyaj dinamiktir; durum değişince renk değişir, ör. sarı kırmızıya döner
//     (StatPearls, "EMS Mass Casualty Triage"): kötüleşen kazazede öne alınır. Bakılmamış
//     kazazededen de önce alınması öneri; danışman onaylayacak.
//   - Süreler ATT eğitim standardından: durumu ağır olan 5, sabit olan 15 dakikada bir
//     (JEMS, "Trend Alert"). Belirsizin 5 dakika olması proje kararı: bilgisi eksik
//     kazazede ağır sayılır.
//   - Morda göz zamanı olmaması proje kararı (10 Aralık 2026; danışman onaylayacak):
//     personelin zamanı yaşam belirtisi olan kazazedelere kalır, sensörler mor kazazedeyi
//     izlemeye devam eder.

#pragma once

#include <cstdint>

#include "akis.h"

enum class Sebep { Kotulesti, IlkBakis, YeniKazazede, Sensor, Goz };

struct SiraOgesi {
  int kazazede = -1;           // kazazedeler dizisindeki yeri (0 = H-01); YeniKazazede'de -1
  Sebep sebep = Sebep::Goz;
  Renk renk = Renk::Belirsiz;  // kazazedenin şu anki rengi
  int32_t gecikmeMs = 0;       // Göz: ölçme zamanı ne kadar geçti
};

struct SiraAyarlari {
  int32_t kirmiziMs = 5 * 60000;   // göz yeniden ölçme aralıkları
  int32_t belirsizMs = 5 * 60000;
  int32_t sariMs = 15 * 60000;
  int32_t yesilMs = 15 * 60000;
};

// Kitin kazazedeleri bileklik sırasıyla verilir. bakilmamisVar: personel bakılmamış
// kazazede olduğunu söyledi. sira en az adet + 1 öğe almalı. Döner: sıradaki öğe
// sayısı; 0 = şu an gidilecek kazazede yok. Açık bir ziyaretin kazazedesi de listede
// olabilir; kol ünitesi onu atlar.
int siraHazirla(const Kazazede kazazedeler[], int adet, bool bakilmamisVar, uint32_t simdiMs,
                SiraOgesi sira[], const SiraAyarlari& ayar = SiraAyarlari{});

// Sıradaki göz ölçme zamanına kalan süre (zamanı geçtiyse 0); ekranda "H-04: 3 dakika
// sonra" için. -1 = göz zamanı olan kazazede yok (ziyareti bitmiş ya da mor olmayan).
int32_t kalanSureMs(const Kazazede kazazedeler[], int adet, uint32_t simdiMs,
                    const SiraAyarlari& ayar = SiraAyarlari{});

// Renk son ziyaretten beri kötüleşti mi?
bool kotulesti(Renk simdi, Renk onceki);

// Önce gidilecek renk küçük sayı alır: kırmızı 0, belirsiz 1, sarı 2, yeşil 3, mor 4. Sıra
// ve QR'daki ATT sırası bunu kullanır. START'ta da yaşam belirtisi olmayan en sondadır.
int renkSirasi(Renk r);

// Sensör kazazedenin üzerinde ve okuma gönderiyor (kıpırdama sensör sorunu değil).
bool yerinde(SensorDurumu d);

// Bileklik bir kazazedede: ziyareti bitti ya da sensörlerinden biri üzerinde.
bool kullanimda(const Kazazede& k, uint32_t simdiMs);
