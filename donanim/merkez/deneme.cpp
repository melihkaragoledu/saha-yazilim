// Merkezin deneme modu: bileklik olmadan ekranı görmek ve göstermek için.
//
// Ekrana simülatörün deprem senaryosu gelir (sim/senaryolar.h): 10 sanal kazazede, bir sanal
// personel. Değerler gerçek ölçüm değildir; her sayfada ve QR'da "DENEME · ÖRNEK VERİ" yazar.
// Ağ açılmaz, kayıt dosyasına dokunulmaz: gerçek olayın kaydı (kit.bin) değişmez.
//
// Olay 13. dakikadan başlar ki tablo ve grafikler dolu gelsin; sonra gerçek hızda ilerler,
// 40. dakikada (ATT geldi) durur.
//   - Tablodaki "DENEME" yazısına dokununca ya da sağ ok tuşuyla: 1 dakika ileri.
//   - Yeni olay → Evet: deneme baştan başlar.
//   - ESC: kapanır.
//
// Çalıştırma: sh donanim/merkez/deneme.sh

#include <SDL.h>
#include <SDL_ttf.h>

#include <cstdio>
#include <optional>

#include "ayar.h"
#include "ekran.h"
#include "senaryolar.h"
#include "simulasyon.h"

namespace {

constexpr int kBaslangicDk = 13;

// std::optional: "Yeni olay"da deneme baştan kurulabilsin diye.
std::optional<Simulasyon> sim;

void ilerlet(int saniye) {
  for (int i = 0; i < saniye; ++i) sim->saniye();
}

void denemeBaslat() {
  const Senaryo deprem = senaryolar()[0];
  SimAyarlari ayar = deprem.ayar;
  ayar.kitNo = kKitNo;
  sim.emplace(deprem.kazazedeler.data(), static_cast<int>(deprem.kazazedeler.size()), ayar);
  ilerlet(kBaslangicDk * 60);
}

}  // namespace

int main() {
  if (SDL_Init(SDL_INIT_VIDEO) != 0 || TTF_Init() != 0) {
    std::printf("Ekran açılamadı: %s\n", SDL_GetError());
    return 1;
  }
  if (!yaziTipleriniAc("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                       "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf")) {
    std::printf("Yazı tipi açılamadı.\n");
    return 1;
  }
  SDL_Window* pencere = SDL_CreateWindow("TRİYAJ-360 deneme", SDL_WINDOWPOS_UNDEFINED,
                                         SDL_WINDOWPOS_UNDEFINED, kMerkezEn, kMerkezBoy,
                                         SDL_WINDOW_FULLSCREEN_DESKTOP);
  SDL_Renderer* cizici = SDL_CreateRenderer(pencere, -1, 0);
  if (pencere == nullptr || cizici == nullptr) {
    std::printf("Ekran açılamadı: %s\n", SDL_GetError());
    return 1;
  }
  SDL_RenderSetLogicalSize(cizici, kMerkezEn, kMerkezBoy);
  std::printf("Deneme modu açıldı. Kapatmak için ESC.\n");

  denemeBaslat();
  EkranSecimi secim;
  secim.deneme = true;
  uint32_t sonSaniye = SDL_GetTicks();
  bool ciz = true;
  bool bitti = false;

  while (!bitti) {
    bool dakikaIleri = false;
    SDL_Event olay;
    bool olayVar = SDL_WaitEventTimeout(&olay, 20) == 1;
    while (olayVar) {
      if (olay.type == SDL_QUIT) bitti = true;
      if (olay.type == SDL_KEYDOWN && olay.key.keysym.sym == SDLK_ESCAPE) bitti = true;
      if (olay.type == SDL_KEYDOWN && olay.key.keysym.sym == SDLK_RIGHT) dakikaIleri = true;
      if (olay.type == SDL_MOUSEBUTTONDOWN) {
        const int x = olay.button.x;
        const int y = olay.button.y;
        if (secim.sayfa == MerkezSayfasi::Tablo && y < 64 && x >= kDenemeX &&
            x < kDenemeX + kDenemeEn) {
          dakikaIleri = true;
        } else {
          dokunuldu(secim, sim->canta(), x, y, sim->simdi());
        }
        if (secim.yeniOlay) {
          secim = EkranSecimi{};
          secim.deneme = true;
          denemeBaslat();
        }
        ciz = true;
      }
      olayVar = SDL_PollEvent(&olay) == 1;
    }

    if (dakikaIleri) {
      ilerlet(60);
      secim.dokunmaMs = sim->simdi();  // atlanan dakika sayfayı kapatmasın
      ciz = true;
    }
    if (farkMs(SDL_GetTicks(), sonSaniye) >= 1000) {
      sonSaniye += 1000;
      sim->saniye();
      ciz = true;
    }
    if (ciz) {
      ekraniCiz(cizici, sim->canta(), secim, sim->simdi());
      SDL_RenderPresent(cizici);
      ciz = false;
    }
  }
  SDL_Quit();
  return 0;
}
