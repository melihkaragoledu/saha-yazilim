// Sıradaki kazazede: personelin hangi kazazedeye gideceği.
//
// Çanta ünitesi kitteki kazazedelere bakıp gidilmesi gerekenleri sıraya koyar; kol
// ünitesi ilkini gösterir ("H-03'e git") ve titreşir. Ekran çizmez; bilgisayarda test
// edilir.
//
// Sebepler, önem sırasıyla:
//   1. Nefesi durdu: son ziyaretten sonra nefesi durdu. Renge bakılmaz: zaten kırmızı olan
//      kazazedenin rengi değişmez, ama personel yine hemen çağrılır.
//   2. Nabzı durdu: son ziyaretten sonra nabzı durdu. 1. sebep gibi.
//   3. Kötüleşti: rengi son ziyaretten beri kötüleşti (yeşilden sarıya ya da kırmızıya;
//      sarıdan, belirsizden ya da mordan kırmızıya) ya da mor oldu. Mordan kırmızıya dönüş
//      iyileşmedir ama acildir: yaşam belirtisi geri geldi. Mor olan kazazedede de personel
//      gözü yeniden ölçtürür.
//   4. Nefes geri geldi: son ziyaret biterken nefes yoktu, şimdi nefes alıyor. Renk
//      kırmızı kalır (nefesi bir kez duran kırmızıdır), yani kötüleşme görülmez; ama
//      mordan kırmızıya dönüş gibi acildir.
//   5. İlk bakış: sensörleri takılı ama ilk ziyareti bitmedi.
//   6. Yeni kazazede: personel bakılmamış kazazede olduğunu söyledi ve boş bileklik var.
//   7. Sensör: bileklik ya da solunum sensörü yerinde değil, kayıp ya da hiç takılmadı.
//      Sensör yerinde değilken kötüleşme görülemez. Takılı sensör uzun süre ölçemiyorsa da
//      çağrılır: renk belirsizse ve son ziyaretin üstünden 5 dakika geçtiyse.
//   8. Göz: göz zamanı geldi ama modül gözü ölçemiyor (göz kapalı, gözlük kaymış, pili
//      bitmiş). Gözü her kazazedenin kendi modülü kendiliğinden ölçer: kırmızıda ve
//      belirsizde 5, sarıda ve yeşilde 15 dakikada bir (gozIstenmeli). Personel ancak
//      kGozDenemeMs boyunca sonuç gelmezse çağrılır. Morda göz zamanı yok: sensörler
//      takılı kalır, belirti dönerse renk kırmızıya döner ve kazazede 3. sebeple öne çıkar.
//      Merkez yeniden açılınca kapalı kalınan süre bilinmez: yüklenen kazazedelerin
//      (gozHemen) göz zamanı hemen gelir.
// Kırmızıda ilk dört sebep acildir: personel bilekliği sürmekte olan ziyareti bırakıp
// gitmeyi önerir (kol.h, Uyari). Nefesi ya da nabzı durana mor olsa da acil gidilir: gözü
// modül ölçtüğü için personel varmadan mor olabilir. Aynı sebepte önce kırmızı, sonra
// belirsiz, sarı, yeşil, mor. Gözde aynı renkte en çok geciken önce (gozHemen'de en uzun
// süredir bakılmayan önce). Sonra bileklik numarası (H-01 önce). Bir kazazede listede bir
// kez, en önemli sebebiyle yer alır. Ziyaret her sebepte aynıdır: göz ölçülür, sensörler
// kontrol edilir; ziyaret bitince sebep kalkar.
//
// Kaynaklar ve kararlar:
//   - START'ta öncelikler herkes değerlendirildikten sonra belirlenir, sonra herkes
//     yeniden kontrol edilir (San Mateo İtfaiyesi, "Triage Step by Step"): yeni
//     kazazede göz ölçümünden önce gelir.
//   - Triyaj dinamiktir; durum değişince renk değişir, ör. sarı kırmızıya döner
//     (StatPearls, "EMS Mass Casualty Triage"): kötüleşen kazazede öne alınır. Bakılmamış
//     kazazededen de önce alınması proje kararı (8 Aralık 2026).
//   - Süreler ATT eğitim standardından: durumu ağır olan 5, sabit olan 15 dakikada bir
//     (JEMS, "Trend Alert"). Belirsizin 5 dakika olması proje kararı: bilgisi eksik
//     kazazede ağır sayılır.
//   - Morda göz zamanı olmaması proje kararı (10 Aralık 2026; 11 Aralık'ta kaldı: proje
//     raporunda mor kazazedeye yeniden gitme kuralı yok): personelin zamanı yaşam belirtisi
//     olan kazazedelere kalır, sensörler mor kazazedeyi izlemeye devam eder.
//   - Yeniden açılınca göz zamanının hemen gelmesi proje kararı (11 Aralık 2026): gerçek
//     saat (RTC) yok, merkez ne kadar kapalı kaldığını bilemez; en kötüsü varsayılır.
//   - Göz modülünün her kazazedede ayrı olması ve kendiliğinden ölçmesi proje kararı
//     (19 Aralık 2026). Eskiden kitte tek modül vardı, gözü ziyarette personel ölçerdi.
//   - Nefesi ya da nabzı duran kırmızıya hemen gidilmesi proje kararı (19 Aralık 2026).
//     Nefesi ya da nabzı baştan beri olmayan için "durdu" denmez: personel onu gördü,
//     boşuna geri çağrılmaz.
//   - Nefesi geri gelene hemen gidilmesi proje kararı (11 Aralık 2026).

#pragma once

#include <cstdint>

#include "akis.h"

// Önem sırasıyla; önce gelen önemli.
enum class Sebep { NefesDurdu, NabizDurdu, Kotulesti, NefesDondu, IlkBakis, YeniKazazede, Sensor, Goz };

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

// Göz zamanı geldikten sonra modül bu süre boyunca ölçemezse personel çağrılır.
constexpr int32_t kGozDenemeMs = 60000;
// Nefesi ya da nabzı duran, rengi kötüleşen kazazedede göz zamanı beklenmez: son ölçüm bu
// kadar eskiyse modül yeniden ölçer.
constexpr int32_t kGozAcilMs = 60000;

// Ziyaret dışında bu kazazedenin göz modülü şimdi ölçmeli mi? İlk ziyareti bitmemiş ya da
// mor kazazedede hayır. Gözü hiç ölçülmediyse ya da sonucu doğrulanacaksa (gozAday) evet.
bool gozIstenmeli(const Kazazede& k, uint32_t simdiMs, const SiraAyarlari& ayar = SiraAyarlari{});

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

// Personel sürmekte olan ziyareti bırakıp bu kazazedeye gitmeli mi? Nefesi ya da nabzı durdu,
// kırmızıya döndü ya da kırmızıda nefesi geri geldi. Burada yazılı: personel bilekliğinin kodu
// (lib/kol) yalnız buna bakar, sira.cpp'siz de derlenir.
inline bool acilGit(Sebep s, Renk r) {
  if (s == Sebep::NefesDurdu || s == Sebep::NabizDurdu) return true;  // kırmızı ya da mor
  return r == Renk::Kirmizi && (s == Sebep::Kotulesti || s == Sebep::NefesDondu);
}

// Önce gidilecek renk küçük sayı alır: kırmızı 0, belirsiz 1, sarı 2, yeşil 3, mor 4. Sıra
// ve QR'daki ATT sırası bunu kullanır. START'ta da yaşam belirtisi olmayan en sondadır.
int renkSirasi(Renk r);

// Sensör kazazedenin üzerinde ve okuma gönderiyor (kıpırdama sensör sorunu değil).
bool yerinde(SensorDurumu d);

// Bileklik bir kazazedede: ziyareti bitti ya da sensörlerinden biri üzerinde.
bool kullanimda(const Kazazede& k, uint32_t simdiMs);
