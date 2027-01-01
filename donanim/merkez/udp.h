// Merkezin Wi-Fi haberleşmesi (Raspberry Pi, Linux): UDP, 4210 numaralı kapı.
//
// Merkez kendi Wi-Fi ağını kurar (KURULUM.md); ağdaki adresi 10.42.0.1. Cihazlar
// mesajlarını bu adrese gönderir. Merkez cihazlara giden mesajları ağdaki herkese gönderir
// (10.42.0.255); her cihaz yalnız kendi kitinin ve kendi numarasının mesajını alır.

#pragma once

#include <cstdint>

constexpr int kAgKapisi = 4210;

bool agiAc();  // Döner: açıldı mı (kapı başka bir programda açıksa açılmaz).

// Gelen bir mesajı m'ye yazar, beklemez. Döner: uzunluğu; gelen mesaj yoksa 0.
// m en az kMesajEnFazlaBayt yer almalı; daha uzun mesaj atılır.
int mesajAl(uint8_t m[]);

// uzunluk 0 ise bir şey göndermez (gönderilecek mesaj yok demektir).
void herkeseGonder(const uint8_t m[], int uzunluk);
