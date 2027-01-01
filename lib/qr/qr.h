// QR resmi: yazıyı siyah beyaz karelere çevirir. Telefon kamerası okutunca yazı görünür.
// Karelerin hesabı hazır kütüphaneden (qrcodegen: Project Nayuki, MIT lisansı). Hata düzeltme
// düzeyi "L": kare sayısı en az, ekranda en iri kare.

#pragma once

#include <cstdint>

#include "qrcodegen.h"

constexpr int kQrEnFazlaBayt = 1600;      // en uzun metin; ekranda en çok 1200 (kayit.h)
constexpr int kQrYenilemeMs = 60000;      // ekrandaki QR dakikada bir yenilenir
constexpr int kQrResimBayt = qrcodegen_BUFFER_LEN_MAX;

// Döner: resim yapılabildi mi. Kenarı qrcodegen_getSize, kareler qrcodegen_getModule verir.
bool qrResmiYap(const char* yazi, uint8_t resim[kQrResimBayt]);
