#include "merkez.h"

#include "udp.h"

void mesajIsle(Canta& canta, const uint8_t m[], int uzunluk, uint32_t kaynak, uint32_t simdiMs) {
  // Bozuk mesaj, başka kitin mesajı ya da merkeze gelmeyen tür işlenmez.
  if (!canta.mesajAl(m, uzunluk, simdiMs)) return;

  const MesajTuru tur = static_cast<MesajTuru>(m[0]);
  uint8_t cevap[kMesajEnFazlaBayt];
  if (tur == MesajTuru::QrIste) {
    for (int p = 0; p < canta.qrParcaAdedi(); ++p) {
      adreseGonder(kaynak, cevap, canta.qrParcaMesajiHazirla(p, cevap));
    }
  }
  if (tur != MesajTuru::Bileklik && tur != MesajTuru::Solunum) {
    herkeseGonder(cevap, canta.ekranMesajiHazirla(simdiMs, cevap));
  }
}

void saniyeIsle(Canta& canta, uint32_t simdiMs) {
  canta.saniye(simdiMs);
  uint8_t m[kMesajEnFazlaBayt];
  herkeseGonder(m, canta.ekranMesajiHazirla(simdiMs, m));
  herkeseGonder(m, canta.yanipSonMesajiHazirla(simdiMs, m));
  herkeseGonder(m, canta.degerMesajiHazirla(simdiMs, m));
  for (int i = 0; i < kKitBoyu; ++i) {
    herkeseGonder(m, canta.durumMesajiHazirla(i, simdiMs, m));
    herkeseGonder(m, canta.gozIsteMesajiHazirla(i, simdiMs, m));
  }
}
