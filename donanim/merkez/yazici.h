// Yazıcı: fişi (fis.h) termal yazıcıya gidecek siyah beyaz resme çevirir ve gönderir.

#pragma once

#include <cstdint>
#include <vector>

#include "canta.h"
#include "fis.h"

// Her satır 48 bayt (384 nokta); her baytın en büyük biti en soldaki nokta, 1 = siyah.
// Termal yazıcıların çoğu resmi bu düzende alır.
constexpr int kFisSatirBayt = kFisEn / 8;

struct FisResmi {
  int boy = 0;  // satır sayısı
  std::vector<uint8_t> bitler;
};

// Döner: resim yapılabildi mi.
bool fisResmiYap(const Canta& canta, int k, uint32_t simdiMs, bool deneme, FisResmi& resim);

// Kazazedenin fişini yazdırır. Döner: ekranda yazılacak sonuç.
const char* fisYazdir(const Canta& canta, int k, uint32_t simdiMs, bool deneme);
