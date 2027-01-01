// Titreşim ve ışık: desene göre motorun ya da ışığın ne zaman açık, ne zaman kapalı olacağı.
//
// Desen: açık, kapalı, açık... süreleri milisaniye; 0 ile biter. Donanım motoru ya da
// ışığı sık sık (en az 10 ms'de bir) "şu an açık mı?" diye sorar ve pini buna göre açıp
// kapatır. Bu dosya donanıma dokunmaz, yalnız zamanı hesaplar; bilgisayarda test edilir.
//
// Saat uint32_t milisaniye; yaklaşık 49 günde başa döner. Zaman farkı int32_t'ye çevrilerek
// bulunur: saat başa dönse de doğru çıkar (bkz. sensor.h, farkMs).

#pragma once

#include <cstdint>

// Desen gecenMs önce başladıysa şu an açık mı. Başlamadan önce ve bittikten sonra kapalı.
bool desenAcik(const int desen[], int32_t gecenMs);

// Desenin toplam süresi, ms.
int desenSuresi(const int desen[]);

// Bilekliğin ışığı. Merkez sıradaki kazazedenin bilekliğine saniyede bir "yanıp sön" mesajı
// gönderir (mesaj.h). Her mesaj ışığı 2 saniye daha yanıp söndürür; mesaj gelmezse (kazazede
// artık sıradaki değil) ışık en geç 2 saniyede söner. Yanıp sönme saniyede bir: 0,5 saniye
// yanık, 0,5 saniye sönük (proje kararı). Art arda gelen mesajlar yanıp sönmeyi baştan
// başlatmaz, ışık düzenli yanıp söner. Saniyede 3'ten az yanıp sönme, ışığa duyarlı epilepsi
// için güvenli sayılır (W3C, WCAG 2.3.1). "Bul" mesajının ışığı da aynı düzendedir; sönük
// yarıda kazazedenin rengi yanar (donanim/bileklik/main.cpp).
constexpr int32_t kYanipSonSureMs = 2000;
constexpr int32_t kIsikYanikMs = 500;
constexpr int32_t kIsikSonukMs = 500;

class BileklikIsigi {
 public:
  void yanipSon(uint32_t simdiMs);            // bu bilekliğe "yanıp sön" mesajı geldi
  bool yanipSonuyor(uint32_t simdiMs) const;  // son mesajın üstünden 2 saniye geçmedi
  bool yanik(uint32_t simdiMs) const;         // ışık şu an yanık mı

 private:

  bool mesajGeldi_ = false;  // en az bir mesaj geldi
  uint32_t basMs_ = 0;       // yanıp sönmenin başladığı an
  uint32_t bitisMs_ = 0;     // son mesajdan 2 saniye sonra
};
