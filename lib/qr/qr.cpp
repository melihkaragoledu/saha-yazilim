#include "qr.h"

bool qrResmiYap(const char* yazi, uint8_t resim[kQrResimBayt]) {
  static uint8_t gecici[kQrResimBayt];  // kütüphanenin çalışma yeri
  return qrcodegen_encodeText(yazi, gecici, resim, qrcodegen_Ecc_LOW, qrcodegen_VERSION_MIN,
                              qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true);
}
