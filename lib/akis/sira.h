// Sıradaki kazazede: personelin hangi kazazedeye gideceği.
//
// Çanta ünitesi kitteki kazazedelere bakıp gidilmesi gerekenleri sıraya koyar; kol
// ünitesi ilkini gösterir ("H-03'e git") ve titreşir. Ekran çizmez; bilgisayarda test
// edilir.
//
// Nabzı, oksijeni ve nefesi sensörler sürekli ölçer: personel belli aralıklarla dolaşmaz,
// yalnız bir sebep varsa çağrılır.
//
// Sebepler, önem sırasıyla:
//   1. Nefesi durdu: son ziyaretten sonra nefesi durdu. Renge bakılmaz: zaten kırmızı olan
//      kazazedenin rengi değişmez, ama personel yine hemen çağrılır.
//   2. Nabzı durdu: son ziyaretten sonra nabzı durdu. 1. sebep gibi.
//   3. Kötüleşti: rengi son ziyaretten beri kötüleşti (yeşilden sarıya ya da kırmızıya;
//      sarıdan, belirsizden ya da mordan kırmızıya) ya da mor oldu. Mordan kırmızıya dönüş
//      iyileşmedir ama acildir: yaşam belirtisi geri geldi.
//   4. Nefes geri geldi: son ziyaret biterken nefes yoktu, şimdi nefes alıyor. Renk
//      kırmızı kalır (nefesi bir kez duran kırmızıdır), yani kötüleşme görülmez; ama
//      mordan kırmızıya dönüş gibi acildir.
//   5. İlk bakış: sensörleri takılı ama ilk ziyareti bitmedi.
//   6. Yeni kazazede: personel bakılmamış kazazede olduğunu söyledi ve boş bileklik var.
//   7. Sensör: bileklik ya da solunum sensörü yerinde değil, kayıp ya da hiç takılmadı.
//      Sensör yerinde değilken kötüleşme görülemez. Takılı sensör uzun süre ölçemiyorsa da
//      çağrılır: renk belirsizse ve son ziyaretin üstünden kBelirsizMs geçtiyse.
// Kırmızıda ilk dört sebep acildir: personel bilekliği sürmekte olan ziyareti bırakıp
// gitmeyi önerir (kol.h, Uyari). Nefesi ya da nabzı durana mor olsa da acil gidilir: ikisi
// de durunca personel varmadan mor olur. Aynı sebepte önce kırmızı, sonra belirsiz, sarı,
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
//   - Belirsizde 5 dakika: ATT eğitim standardında durumu ağır olana 5 dakikada bir yeniden
//     bakılır (JEMS, "Trend Alert"); bilgisi eksik kazazede ağır sayılır (proje kararı).
//   - Göz modülü projeden çıkınca 5 ve 15 dakikalık göz zamanı da kalktı (19 Aralık 2026).
//   - Nefesi ya da nabzı duran kırmızıya hemen gidilmesi proje kararı (19 Aralık 2026).
//     Nefesi ya da nabzı baştan beri olmayan için "durdu" denmez: personel onu gördü,
//     boşuna geri çağrılmaz.
//   - Nefesi geri gelene hemen gidilmesi proje kararı (11 Aralık 2026).

#pragma once

#include <cstdint>

#include "akis.h"

// Önem sırasıyla; önce gelen önemli.
enum class Sebep { NefesDurdu, NabizDurdu, Kotulesti, NefesDondu, IlkBakis, YeniKazazede, Sensor };

struct SiraOgesi {
  int kazazede = -1;           // kazazedeler dizisindeki yeri (0 = H-01); YeniKazazede'de -1
  Sebep sebep = Sebep::Sensor;
  Renk renk = Renk::Belirsiz;  // kazazedenin şu anki rengi
};

// Sensörler takılıyken renk bu kadar süre belirsiz kalırsa personel çağrılır.
constexpr int32_t kBelirsizMs = 5 * 60000;

// Kitin kazazedeleri bileklik sırasıyla verilir. bakilmamisVar: personel bakılmamış
// kazazede olduğunu söyledi. sira en az adet + 1 öğe almalı. Döner: sıradaki öğe
// sayısı; 0 = şu an gidilecek kazazede yok. Açık bir ziyaretin kazazedesi de listede
// olabilir; kol ünitesi onu atlar.
int siraHazirla(const Kazazede kazazedeler[], int adet, bool bakilmamisVar, uint32_t simdiMs,
                SiraOgesi sira[]);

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
