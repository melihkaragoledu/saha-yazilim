// Merkezin haberleşme işi: saniyede bir bilekliklere gidecek mesajları gönderir. Ekrandan ve
// soketten ayrıdır: bilgisayarda sahte ağla test edilir.
//   - sıradaki kazazedenin bilekliğine "yanıp sön",
//   - tablette aranan kazazedenin bilekliğine "bul",
//   - kullanımdaki her bilekliğe durumu (renk, değerler).

#pragma once

#include <cstdint>

#include "canta.h"

// Saniyede bir.
void saniyeIsle(Canta& canta, uint32_t simdiMs);
