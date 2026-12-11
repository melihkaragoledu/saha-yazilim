#include "ag.h"

#include <WiFi.h>
#include <WiFiUdp.h>

#include <cstdio>

#include "ayar.h"
#include "mesaj.h"

namespace {

WiFiUDP udp;
const IPAddress kMerkez(10, 42, 0, 1);
constexpr uint16_t kKapi = 4210;

}  // namespace

void agiBaslat() {
  char ad[16];
  std::snprintf(ad, sizeof ad, "TRIYAJ-%03d", kKitNo);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);  // koparsa kendisi yeniden bağlanır
  WiFi.begin(ad, kAgSifresi);   // beklemez; bağlantı arkada kurulur
  udp.begin(kKapi);
}

bool agaBagli() { return WiFi.status() == WL_CONNECTED; }

void merkezeGonder(const uint8_t m[], int uzunluk) {
  if (!agaBagli() || uzunluk <= 0) return;
  udp.beginPacket(kMerkez, kKapi);
  udp.write(m, uzunluk);
  udp.endPacket();
}

int gelenMesaj(uint8_t m[]) {
  const int uzunluk = udp.parsePacket();
  if (uzunluk <= 0 || uzunluk > kMesajEnFazlaBayt) return 0;  // yok ya da bizim mesajımız değil
  return udp.read(m, uzunluk);
}
