// Göz maskesi: kapalı göz kapağının altındaki göz hareketini ve sıcaklığı ölçer.
//
// Donanımdan bağımsızdır: maskenin sürücüsü (donanım gelince yazılacak) maskenin
// gönderdiği her okumayı MaskeOkuma'ya çevirip ekle() ile verir. Saat de dışarıdan
// verilir; bu yüzden bilgisayarda test edilir.
//
// Danışman (6 Aralık 2026): maske göz ve kirpik hareketini ölçer; göz 3 saniye ölçülür,
// ara verilir, 3 kez tekrarlanır. İçinde sıcaklık sensörü var. Yazılım bunu şöyle
// bekler (donanım belli olunca elektronikçiyle kesinleşecek):
//   - Maske saniyede bir okuma gönderir: maske yüzde mi, son sıcaklık.
//   - Bir göz ölçümü (3 saniye) bitince sonucu o saniyenin okumasında gelir:
//     hareket var ya da yok.
//
// Göz hareketi ve sıcaklık rengi etkilemez, kayda girer (proje kararı, kaynaklara göre):
//   - Kapalı kapak altındaki göz hareketi bilincin açık olduğunu göstermez: komadaki
//     kişide de gezinen göz hareketleri olur (EyeWiki, "Neuro-ophthalmic Findings in Coma").
//   - Hareketin olmaması da bilincin kapalı olduğunu göstermez: uykunun yaklaşık
//     %75-80'i göz hareketsiz geçer (StatPearls, "Physiology, Sleep Stages").
//   - Maske deri sıcaklığını ölçer, vücut iç sıcaklığını değil. Alından ölçen sensörler
//     soğukta belirgin şekilde sapar (Masè ve ark., Frontiers in Physiology, 2022);
//     afette soğuk sık olduğu için bu değerle hipotermi kararı verilmez.
//
// Durumlar: maske yerinde değilse (yüzden çıktı) göz ölçümü ve sıcaklık alınmaz.
// Yeniden takılınca ya da okumalar 5 saniyeden uzun kesilince ölçüm baştan başlar.

#pragma once

#include <cstdint>

#include "sensor.h"

// Maskenin gönderdiği bir okuma.
struct MaskeOkuma {
  uint32_t zamanMs = 0;  // çanta ünitesinin saatine göre okuma zamanı
  bool takili = false;   // maske yüzde, sensörler deriye değiyor mu?
  int goz = -1;          // bu okumada biten göz ölçümü: 1 hareket var, 0 yok, -1 ölçüm bitmedi
  int sicaklik = -1;     // onda bir derece (365 = 36,5 °C); -1 = bu okumada ölçülmedi
};

struct MaskeAyarlari {
  int32_t kayipMs = 5000;  // bu süre okuma gelmezse maske kayıp sayılır
};

class Maske {
 public:
  explicit Maske(const MaskeAyarlari& ayar = MaskeAyarlari{});

  // Yeni okuma. Okumalar zaman sırasıyla gelmeli; sondakinden eski okuma yok sayılır.
  void ekle(const MaskeOkuma& o);

  // Okuyor: maske yerinde, göz ölçümü henüz gelmedi. Gecerli: göz ölçümü geldi.
  SensorDurumu durum(uint32_t simdiMs) const;

  // Maske yerindeyken biten bütün göz ölçümleri ve bunlardan hareket görülenler.
  // Hiç sıfırlanmaz; kazazedenin dakika kaydı iki çağrı arasındaki farkı alır.
  int olcumSayisi() const { return olcumSayisi_; }
  int hareketSayisi() const { return hareketSayisi_; }

  int sonGoz() const { return sonGoz_; }  // son göz ölçümü: 1, 0; -1 = bu oturumda yok
  int sicaklik(uint32_t simdiMs) const;   // son sıcaklık; maske yerinde değilse -1

 private:
  MaskeAyarlari ayar_;
  bool okumaVar_ = false;
  uint32_t sonMs_ = 0;
  bool takili_ = false;
  int olcumSayisi_ = 0;
  int hareketSayisi_ = 0;
  int sonGoz_ = -1;
  int sicaklik_ = -1;
};
