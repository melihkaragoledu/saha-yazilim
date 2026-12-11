// Linux'un UDP soketi. Bilgisayardaki testte bu dosyanın yerine sahtesi kullanılır.

#include "udp.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "mesaj.h"

namespace {

int soket = -1;

void gonder(uint32_t adres, const uint8_t m[], int uzunluk) {
  if (soket < 0 || uzunluk <= 0) return;
  sockaddr_in hedef = {};
  hedef.sin_family = AF_INET;
  hedef.sin_port = htons(kAgKapisi);
  hedef.sin_addr.s_addr = adres;
  sendto(soket, m, uzunluk, 0, reinterpret_cast<sockaddr*>(&hedef), sizeof hedef);
}

}  // namespace

bool agiAc() {
  soket = socket(AF_INET, SOCK_DGRAM, 0);
  if (soket < 0) return false;
  int evet = 1;
  setsockopt(soket, SOL_SOCKET, SO_BROADCAST, &evet, sizeof evet);  // herkese gönderme izni
  setsockopt(soket, SOL_SOCKET, SO_REUSEADDR, &evet, sizeof evet);
  sockaddr_in adres = {};
  adres.sin_family = AF_INET;
  adres.sin_port = htons(kAgKapisi);
  adres.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(soket, reinterpret_cast<sockaddr*>(&adres), sizeof adres) < 0) {
    close(soket);
    soket = -1;
    return false;
  }
  fcntl(soket, F_SETFL, O_NONBLOCK);  // mesaj yokken beklemesin
  return true;
}

int mesajAl(uint8_t m[], uint32_t& kaynak) {
  if (soket < 0) return 0;
  while (true) {
    uint8_t gelen[kMesajEnFazlaBayt + 1];
    sockaddr_in gonderen = {};
    socklen_t boy = sizeof gonderen;
    const int n = static_cast<int>(recvfrom(soket, gelen, sizeof gelen, 0,
                                            reinterpret_cast<sockaddr*>(&gonderen), &boy));
    if (n <= 0) return 0;  // gelen mesaj yok
    // Merkezin herkese gönderdiği mesajlar kendisine de gelir; onlar atılır.
    if (gonderen.sin_addr.s_addr == inet_addr("10.42.0.1")) continue;
    if (n > kMesajEnFazlaBayt) continue;  // bizim mesajımız olamayacak kadar uzun
    for (int i = 0; i < n; ++i) m[i] = gelen[i];
    kaynak = gonderen.sin_addr.s_addr;
    return n;
  }
}

void herkeseGonder(const uint8_t m[], int uzunluk) {
  gonder(inet_addr("10.42.0.255"), m, uzunluk);
}

void adreseGonder(uint32_t adres, const uint8_t m[], int uzunluk) { gonder(adres, m, uzunluk); }
