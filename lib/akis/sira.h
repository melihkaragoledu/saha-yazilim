// Sıradaki kazazede: personelin hangi kazazedeye gideceği.
//
// Çanta ünitesi kitteki kazazedelere bakıp gidilmesi gerekenleri sıraya koyar; kol
// ünitesi ilkini gösterir ("H-03'e git") ve titreşir. Ekran çizmez; bilgisayarda test
// edilir.
//
// Nabzı ve oksijeni cihazlar sürekli ölçer: personel belli aralıklarla dolaşmaz, yalnız bir
// sebep varsa çağrılır.
//
// Sebepler, önem sırasıyla:
//   1. Nabzı durdu: son ziyaretten sonra nabzı durdu. Renge bakılmaz: zaten kırmızı olan
//      kazazedenin rengi değişmez, ama personel yine hemen çağrılır.
//   2. Kötüleşti: rengi son ziyaretten beri kötüleşti (yeşilden sarıya ya da kırmızıya;
//      sarıdan ya da belirsizden kırmızıya). Kırmızıdan mora dönüş (15 dakikadır nabız yok)
//      için çağrılmaz: personel nabzın olmadığını biliyor. Bir değer ölçülemediği için sarı
//      olan kötüleşmiş sayılmaz, 5. sebeple çağrılır.
//   3. Nabzı geri geldi: son ziyaret biterken nabız yoktu, şimdi var.
//   4. İlk bakış: cihazları takılı ama ilk ziyareti bitmedi.
//      Yeni kazazede: personel bakılmamış kazazede olduğunu söyledi ve boş bileklik var.
//   5. Sensör: bilek ya da parmak cihazı yerinde değil, kayıp ya da ölçemiyor. Takılı cihaz
//      ölçemiyorsa son ziyaretin üstünden kBelirsizMs geçince çağrılır. Personelin son
//      ziyarette gördüğü sorun için (ör. parmak yaralı, cihaz takılamıyor) yeniden çağrılmaz;
//      iki değer de yoksa (renk belirsiz) kBelirsizMs sonra yine çağrılır.
// Kırmızıda ilk üç sebep acildir: personel bilekliği sürmekte olan ziyareti bırakıp gitmeyi
// önerir (kol.h, Uyari). Aynı sebepte önce kırmızı, sonra belirsiz, sarı,
// yeşil, mor; sonra bileklik numarası (H-01 önce). Bir kazazede listede bir kez, en önemli
// sebebiyle yer alır. Ziyaret her sebepte aynıdır: sensörler kontrol edilir; ziyaret bitince
// sebep kalkar.
//
// Kaynaklar ve kararlar:
//   - START'ta öncelikler herkes değerlendirildikten sonra belirlenir, sonra herkes
//     yeniden kontrol edilir (San Mateo İtfaiyesi, "Triage Step by Step"). Yeniden kontrolü
//     burada sensörler yapar.
//   - Triyaj dinamiktir; durum değişince renk değişir, ör. sarı kırmızıya döner
//     (StatPearls, "EMS Mass Casualty Triage"): kötüleşen kazazede öne alınır. Bakılmamış
//     kazazededen de önce alınması proje kararı (8 Aralık 2026).
//   - 5 dakika: ATT eğitim standardında durumu ağır olana 5 dakikada bir yeniden bakılır
//     (JEMS, "Trend Alert"); bilgisi eksik kazazede ağır sayılır (proje kararı).
//   - Nabzı duran ve nabzı geri gelen kırmızıya hemen gidilmesi proje kararı. Nabzı baştan
//     beri olmayan için "durdu" denmez: personel onu gördü, boşuna geri çağrılmaz.

#pragma once

#include <cstdint>

#include "akis.h"

// Önem sırasıyla; önce gelen önemli.
enum class Sebep { NabizDurdu, Kotulesti, NabizDondu, IlkBakis, YeniKazazede, Sensor };

struct SiraOgesi {
  int kazazede = -1;           // kazazedeler dizisindeki yeri (0 = H-01); YeniKazazede'de -1
  Sebep sebep = Sebep::Sensor;
  Renk renk = Renk::Belirsiz;  // kazazedenin şu anki rengi
};

// Bilgileri (bilgi.h) sorulacak kazazede; -1 = yok. Yalnız gidilecek kimse yokken sorulur (buna
// çanta bakar). Önce az ertelenen; sonra yarım kalan; sonra kırmızı, belirsiz, sarı, yeşil; sonra bileklik
// numarası. İlk bakışı bitmeyene, nabzı olmayana ve mora sorulmaz. simdiki: şu an sorulan;
// hâlâ sorulabiliyorsa o kalır, renk oynadıkça personel oradan oraya gönderilmez.
int bilgiSirasi(const Kazazede kazazedeler[], int adet, uint32_t simdiMs, int simdiki);

// Takılı cihaz ölçemiyorsa son ziyaretten bu kadar sonra personel çağrılır.
constexpr int32_t kBelirsizMs = 5 * 60000;

// Kitin kazazedeleri bileklik sırasıyla verilir. bakilmamisVar: personel bakılmamış
// kazazede olduğunu söyledi. sira en az adet + 1 öğe almalı. Döner: sıradaki öğe
// sayısı; 0 = şu an gidilecek kazazede yok. Açık bir ziyaretin kazazedesi de listede
// olabilir; kol ünitesi onu atlar.
int siraHazirla(const Kazazede kazazedeler[], int adet, bool bakilmamisVar, uint32_t simdiMs,
                SiraOgesi sira[]);

// Renk son ziyaretten beri kötüleşti mi?
bool kotulesti(Renk simdi, Renk onceki);

// Personel sürmekte olan ziyareti bırakıp bu kazazedeye gitmeli mi? Nabzı durdu, kırmızıya
// döndü ya da kırmızıda nabzı geri geldi. Burada yazılı: personel bilekliğinin kodu (lib/kol)
// yalnız buna bakar, sira.cpp'siz de derlenir.
inline bool acilGit(Sebep s, Renk r) {
  if (s == Sebep::NabizDurdu) return true;
  return r == Renk::Kirmizi && (s == Sebep::Kotulesti || s == Sebep::NabizDondu);
}

// Önce gidilecek renk küçük sayı alır: kırmızı 0, belirsiz 1, sarı 2, yeşil 3, mor 4. Sıra
// ve QR'daki ATT sırası bunu kullanır. START'ta da yaşam belirtisi olmayan en sondadır.
int renkSirasi(Renk r);

// Sensör kazazedenin üzerinde ve okuma gönderiyor (kıpırdama sensör sorunu değil).
bool yerinde(SensorDurumu d);

// Bileklik bir kazazedede: ziyareti bitti, yaş grubu seçildi ya da
// sensörlerinden biri üzerinde.
bool kullanimda(const Kazazede& k, uint32_t simdiMs);
