// Sıradaki kazazede: personelin hangi kazazedeye gideceği.
//
// Merkez kitteki kazazedelere bakıp gidilmesi gerekenleri sıraya koyar; tablet ilkini
// gösterir ("ÖNCELİKLİ KAZAZEDE H03"). Ekran çizmez; bilgisayarda test edilir.
//
// Nabzı ve oksijeni cihazlar sürekli ölçer: personel belli aralıklarla dolaşmaz, yalnız bir
// sebep varsa çağrılır.
//
// Sebepler, önem sırasıyla:
//   1. Nabzı durdu: son bakıştan sonra nabzı durdu. Renge bakılmaz: zaten kırmızı olan
//      kazazedenin rengi değişmez, ama personel yine hemen çağrılır.
//   2. Kötüleşti: rengi son bakıştan beri kötüleşti (yeşilden sarıya ya da kırmızıya;
//      sarıdan ya da belirsizden kırmızıya). Kırmızıdan mora dönüş (15 dakikadır nabız yok)
//      için çağrılmaz: personel nabzın olmadığını biliyor. Bir değer ölçülemediği için sarı
//      olan kötüleşmiş sayılmaz, 5. sebeple çağrılır.
//   3. Nabzı geri geldi: son bakışta nabız yoktu, şimdi var.
//   4. İlk bakış: cihazları takılı ama personel henüz "Baktım" demedi.
//   5. Sensör: bilek ya da parmak cihazı yerinde değil, kayıp ya da ölçemiyor. Takılı cihaz
//      ölçemiyorsa son bakışın üstünden kBelirsizMs geçince çağrılır. Personelin son
//      bakışta gördüğü sorun için (ör. parmak yaralı, cihaz takılamıyor) yeniden çağrılmaz;
//      iki değer de yoksa (renk belirsiz) kBelirsizMs sonra yine çağrılır.
// Kırmızıda ilk üç sebep acildir: personel başkasının sayfasındaysa tablet üstte "ÖNCE
// BURAYA GİT" yazar. Aynı sebepte önce kırmızı, sonra belirsiz, sarı,
// yeşil, mor; sonra bileklik numarası (H-01 önce). Bir kazazede listede bir kez, en önemli
// sebebiyle yer alır. Bakış her sebepte aynıdır: cihazlar kontrol edilir; "Baktım" denince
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
enum class Sebep { NabizDurdu, Kotulesti, NabizDondu, IlkBakis, Sensor };

struct SiraOgesi {
  int kazazede = -1;           // kazazedeler dizisindeki yeri (0 = H01)
  Sebep sebep = Sebep::Sensor;
  Renk renk = Renk::Belirsiz;  // kazazedenin şu anki rengi
};

// Bilgileri (bilgi.h) sorulacak kazazede; -1 = yok. Yalnız gidilecek kimse yokken sorulur (buna
// çanta bakar). Önce az ertelenen; sonra yarım kalan; sonra kırmızı, belirsiz, sarı, yeşil; sonra bileklik
// numarası. İlk bakışı bitmeyene, nabzı olmayana ve mora sorulmaz. simdiki: şu an sorulan;
// hâlâ sorulabiliyorsa o kalır, renk oynadıkça personel oradan oraya gönderilmez.
int bilgiSirasi(const Kazazede kazazedeler[], int adet, uint32_t simdiMs, int simdiki);

// Takılı cihaz ölçemiyorsa son bakıştan bu kadar sonra personel çağrılır.
constexpr int32_t kBelirsizMs = 5 * 60000;

// Kitin kazazedeleri bileklik sırasıyla verilir. sira en az adet öğe almalı. Döner: sıradaki
// öğe sayısı; 0 = şu an gidilecek kazazede yok.
int siraHazirla(const Kazazede kazazedeler[], int adet, uint32_t simdiMs, SiraOgesi sira[]);

// Renk son bakıştan beri kötüleşti mi?
bool kotulesti(Renk simdi, Renk onceki);

// Personel elindeki işi bırakıp bu kazazedeye gitmeli mi? Nabzı durdu, kırmızıya döndü ya da
// kırmızıda nabzı geri geldi.
bool acilGit(Sebep s, Renk r);

// Önce gidilecek renk küçük sayı alır: kırmızı 0, belirsiz 1, sarı 2, yeşil 3, mor 4. Sıra
// ve QR'daki ATT sırası bunu kullanır. START'ta da yaşam belirtisi olmayan en sondadır.
int renkSirasi(Renk r);

// Sensör kazazedenin üzerinde ve okuma gönderiyor (kıpırdama sensör sorunu değil).
bool yerinde(SensorDurumu d);

// Bileklik bir kazazedede: bakıldı, yaş grubu seçildi ya da
// sensörlerinden biri üzerinde.
bool kullanimda(const Kazazede& k, uint32_t simdiMs);
