#include "merkez.h"

#include "udp.h"

void saniyeIsle(Canta& canta, uint32_t simdiMs) {
  canta.saniye(simdiMs);
  uint8_t m[kMesajEnFazlaBayt];
  herkeseGonder(m, canta.yanipSonMesajiHazirla(simdiMs, m));
  herkeseGonder(m, canta.bulMesajiHazirla(simdiMs, m));
  for (int i = 0; i < kKitBoyu; ++i) {
    herkeseGonder(m, canta.durumMesajiHazirla(i, simdiMs, m));
  }
}
