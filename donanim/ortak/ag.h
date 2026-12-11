// Merkezin Wi-Fi ağı: bağlanma, merkeze mesaj gönderme, gelen mesajı alma. Bütün ESP32
// cihazlarında aynı. Ağın kuralları donanim/README.md'de (Haberleşme).
//
// Bağlantı koparsa cihaz kendisi yeniden bağlanır. Bağlı değilken gönderilen mesaj gider
// gibi yapılır ama kaybolur; mesajlar saniyede bir yinelendiği için sonraki yerini alır.

#pragma once

#include <cstdint>

void agiBaslat();  // setup() içinde bir kez
bool agaBagli();
void merkezeGonder(const uint8_t m[], int uzunluk);

// Gelen bir mesajı m'ye yazar. Döner: mesajın uzunluğu; gelen mesaj yoksa 0.
// m en az kMesajEnFazlaBayt (mesaj.h) yer almalı; daha uzun mesaj atılır.
int gelenMesaj(uint8_t m[]);
