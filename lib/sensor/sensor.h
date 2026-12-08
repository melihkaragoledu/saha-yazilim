// Sensörlerin ortak parçaları: durum listesi ve zaman farkı.

#pragma once

#include <cstdint>

// Bir sensörün durumu. Kol ünitesi bunu simge olarak gösterir.
enum class SensorDurumu {
  BagliDegil,  // hiç okuma gelmedi: sensör takılmadı ya da eşleşmedi
  Okuyor,      // okuma geliyor, karar için henüz yeterli değil
  Gecerli,     // karar verildi (ör. "nabız var", "nabız yok", nefes hızı ölçüldü)
  Kararsiz,    // okuma geliyor ama güvenilmez: kıpırdama ya da zayıf sinyal (sadece bileklik)
  TemasYok,    // sensör yerinde değil: bileklik deriye değmiyor ya da kanül burunda değil
  Kayip        // bir süredir okuma gelmiyor: menzil dışı ya da pil bitti
};

// a - b, milisaniye. Çanta ünitesinin saati uint32_t; yaklaşık 49 günde başa döner.
// Bu çıkarma, saat başa dönse de doğru farkı verir.
inline int32_t farkMs(uint32_t a, uint32_t b) { return static_cast<int32_t>(a - b); }
