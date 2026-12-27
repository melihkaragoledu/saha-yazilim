// Hazır senaryolar: sahnedeki kazazedeler ve simülasyon ayarları.
//
//   deprem     10 kazazede, ATT 40. dakikada. Durağan kazazedeler yanında: nabzı hiç
//              olmayan, yavaş kötüleşen (iç kanama), nabzı aniden duran ve 15 dakika sonra
//              mor olan, bilek cihazı çıkan, parmak cihazının pili biten, kıpırdayan; korkmuş
//              çocuk ve nabzı hızlı bebek.
//   okul       Okulda bayılan bir öğrenci; ATT 12. dakikada. Nabzı birkaç dakikada düzelir.
//   kalabalik  12 kazazede, kitte 10 bileklik; ATT 30. dakikada.
//   oncelik    10 kazazede, ATT 25. dakikada. İlk bakışlar sürerken biri kötüleşir, birinin
//              nabzı azalarak durur (15 dakika sonra mor): öncelik sırası değişir. Birinin
//              parmağı yaralıdır (oksijeni ölçülemez), biri bilek cihazını çıkarır. Merkezin
//              deneme modu bunu gösterir.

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
