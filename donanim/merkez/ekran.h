// Merkezin ekranı (7" dokunmatik, dikey, 720 × 1280). SDL2 ile çizilir, yazılar SDL2_ttf ile.
//
// Dört sayfa:
//   - Tablo: kitteki kazazedeler, her biri bir satır: bileklik ve renk, nabız, oksijen,
//     nefes, göz tepkisi, son bakıştan beri geçen süre; sensör sorunu varsa altında.
//     Üstte renklere göre sayılar, sıradaki kazazede ve sürmekte olan ziyaret; sağ üstte
//     "Yeni olay" düğmesi. Altta "Olay özeti QR" düğmesi. Bir satıra dokununca o
//     kazazedenin sayfası açılır.
//   - Kazazede: rengi ve sebebi, değerleri, son 30 dakikanın grafikleri (nabız, nefes,
//     oksijen; dakika kayıtlarından). Altta "ATT için QR" düğmesi.
//   - QR: ATT'nin telefonla okutacağı metin (lib/kayit: olay özeti ya da kazazedenin
//     metni). Dakikada bir yenilenir (danışman: dinamik QR).
//   - Yeni olay: "Emin misiniz?" Yanlışlıkla basılmasın diye "Evet" düğmesi "Yeni olay"
//     düğmesinden uzakta. Evet denince eski olay arşive yazılır, kit boşalır (main.cpp).
// Gizlilik: 5 dakika dokunulmazsa ekran tabloya döner (personel bilekliğindeki QR de 5
// dakikada kapanır).

#pragma once

#include <SDL.h>

#include <cstdint>

#include "canta.h"

enum class MerkezSayfasi { Tablo, Kazazede, Qr, YeniOlay };

struct EkranSecimi {
  MerkezSayfasi sayfa = MerkezSayfasi::Tablo;
  int kazazede = -1;       // Kazazede ve QR sayfasının kazazedesi; QR'da -1 = olay özeti
  uint32_t dokunmaMs = 0;  // son dokunulan an
  bool yeniOlay = false;     // "Evet" denildi: main eski olayı arşive yazar, kiti boşaltır
  bool arsivHatasi = false;  // arşiv yazılamadı: yeni olay başlamadı, sayfada yazılır
};

// Yazı tiplerini açar (ör. DejaVuSans.ttf ve DejaVuSans-Bold.ttf). Döner: açıldı mı.
bool yaziTipleriniAc(const char* normal, const char* kalin);

void ekraniCiz(SDL_Renderer* cizici, const Canta& canta, EkranSecimi& secim, uint32_t simdiMs);

// Ekrana dokunuldu (x, y: 720 × 1280 ekrandaki yer).
void dokunuldu(EkranSecimi& secim, const Canta& canta, int x, int y, uint32_t simdiMs);
