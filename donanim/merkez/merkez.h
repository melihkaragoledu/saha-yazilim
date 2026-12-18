// Merkezin haberleşme işi: cihazlardan gelen mesajları çantaya (lib/haber/canta.h) verir,
// cihazlara gidecek mesajları gönderir. Ekrandan ve soketten ayrıdır: bilgisayarda sahte
// ağla test edilir.
//
// Saniyede bir gidenler (herkese):
//   - personel bilekliğine ekran bilgisi (sıradaki kazazede, sürmekte olan ziyaret),
//   - sıradaki kazazedenin bilekliğine "yanıp sön",
//   - kullanımdaki her bilekliğe durumu (renk, değerler, ziyarette mi),
//   - göz ölçme zamanı gelen kazazedenin göz modülüne "ölç",
//   - test modunda personel bilekliğine seçilen kazazedenin değerleri.
// Gelen mesajdan sonra:
//   - Sensör okuması dışındaki her mesaj (düğme, personelin girişi, göz sonucu, QR isteği)
//     ziyaretin ekranını değiştirebilir: yeni ekran bilgisi beklemeden hemen gider.
//   - QR isteğinin cevabı (QR metninin parçaları) isteyen cihaza doğrudan gider. Wi-Fi
//     doğrudan gönderilen mesajın ulaştığını denetler, ulaşmazsa yeniden gönderir;
//     herkese gönderilen mesajda bunu yapmaz. QR parçaları saniyede bir yinelenmez,
//     kaybolmamalı.

#pragma once

#include <cstdint>

#include "canta.h"

// Cihazdan gelen mesaj. kaynak: gönderenin adresi.
void mesajIsle(Canta& canta, const uint8_t m[], int uzunluk, uint32_t kaynak, uint32_t simdiMs);

// Saniyede bir.
void saniyeIsle(Canta& canta, uint32_t simdiMs);
