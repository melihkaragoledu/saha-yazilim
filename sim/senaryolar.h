// Hazır senaryolar: sahnedeki kazazedeler ve simülasyon ayarları.
//
//   deprem     10 kazazede, ATT 40. dakikada. Durağan kazazedeler yanında: nefesi hiç
//              olmayan, yavaş kötüleşen (iç kanama), nefesi aniden duran ve sonra yaşam
//              belirtisi alınamayan (mor), bilekliği gevşeyen, solunum sensörünün pili
//              biten, kıpırdayan; korkmuş çocuk ve nefesi çok hızlı bebek.
//   okul       Okulda bayılan bir öğrenci; ATT 12. dakikada. Nabzı birkaç dakikada düzelir.
//   kalabalik  12 kazazede, kitte 10 bileklik; ATT 30. dakikada.
//   oncelik    10 kazazede, ATT 20. dakikada. İlk bakışlar sürerken biri kötüleşir, birinin
//              nefesi ve sonra nabzı durur: öncelik sırası değişir. Merkezin deneme modu bunu
//              gösterir.

#pragma once

#include <vector>

#include "simulasyon.h"

struct Senaryo {
  const char* ad;
  const char* tarif;
  std::vector<SanalKazazede> kazazedeler;
  SimAyarlari ayar;
};

std::vector<Senaryo> senaryolar();

constexpr uint32_t dakika(double d) { return static_cast<uint32_t>(d * 60000); }
