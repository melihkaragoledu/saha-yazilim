// Merkezin programı (Raspberry Pi 5, 7" dokunmatik ekran). Kurulumu: KURULUM.md.
//
// Eskiden "çanta ünitesi" denen iş burada: cihazlardan gelen mesajlar (merkez.h), renk ve
// sıra kararı (lib/haber/canta.h), kalıcı kayıt (dakikada bir kit.bin), ekran (ekran.h).
//
// Çalıştırma: ./merkez [normal yazı tipi] [kalın yazı tipi]
// Yazı tipi verilmezse Raspberry Pi'deki DejaVu yazı tipleri kullanılır. ESC ile çıkılır.

#include <SDL.h>
#include <SDL_ttf.h>

#include <cstdio>

#include "ayar.h"  // kKitNo: cihazlardakiyle aynı dosya (donanim/ortak/ayar.h)
#include "canta.h"
#include "ekran.h"
#include "merkez.h"
#include "udp.h"

namespace {

// Programın çalıştığı klasörde. Program kapanıp açılınca (ya da elektrik kesilince)
// kazazedelerin kaydı buradan geri okunur.
const char* kKayitDosyasi = "kit.bin";

Canta canta(kKitNo);

}  // namespace

int main(int argc, char* argv[]) {
  const char* normal = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
  const char* kalin = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf";
  if (argc > 2) {
    normal = argv[1];
    kalin = argv[2];
  }

  if (!agiAc()) {
    std::printf("4210 numaralı kapı açılamadı: merkez programı zaten çalışıyor olabilir.\n");
    return 1;
  }
  if (SDL_Init(SDL_INIT_VIDEO) != 0 || TTF_Init() != 0) {
    std::printf("Ekran açılamadı: %s\n", SDL_GetError());
    return 1;
  }
  if (!yaziTipleriniAc(normal, kalin)) {
    std::printf("Yazı tipi açılamadı: %s\n", normal);
    return 1;
  }
  SDL_Window* pencere = SDL_CreateWindow("TRİYAJ-360", SDL_WINDOWPOS_UNDEFINED,
                                         SDL_WINDOWPOS_UNDEFINED, 720, 1280,
                                         SDL_WINDOW_FULLSCREEN_DESKTOP);
  SDL_Renderer* cizici = SDL_CreateRenderer(pencere, -1, 0);
  if (pencere == nullptr || cizici == nullptr) {
    std::printf("Ekran açılamadı: %s\n", SDL_GetError());
    return 1;
  }
  // Ekran ne boyda olursa olsun 720 × 1280 gibi çizilir; dokunulan yer de bu ölçüye çevrilir.
  SDL_RenderSetLogicalSize(cizici, 720, 1280);
  SDL_ShowCursor(SDL_DISABLE);  // dokunmatik ekranda fare oku gerekmez

  uint32_t simdi = SDL_GetTicks();
  if (canta.yukle(simdi, kKayitDosyasi)) std::printf("Kayıt geri okundu: %s\n", kKayitDosyasi);
  uint32_t sonSaniye = simdi;
  uint32_t sonKayit = simdi;
  EkranSecimi secim;
  bool ciz = true;
  bool bitti = false;

  while (!bitti) {
    // Ekrandan gelenler. 20 ms'den uzun beklenmez: ağdan gelen mesajlar da okunmalı.
    SDL_Event olay;
    bool olayVar = SDL_WaitEventTimeout(&olay, 20) == 1;
    while (olayVar) {
      simdi = SDL_GetTicks();
      if (olay.type == SDL_QUIT) bitti = true;
      if (olay.type == SDL_KEYDOWN && olay.key.keysym.sym == SDLK_ESCAPE) bitti = true;
      // Dokunmatik ekrana dokunmak da fare tıklaması olarak gelir.
      if (olay.type == SDL_MOUSEBUTTONDOWN) {
        dokunuldu(secim, canta, olay.button.x, olay.button.y, simdi);
        ciz = true;
      }
      olayVar = SDL_PollEvent(&olay) == 1;
    }

    // Ağdan gelenler.
    uint8_t m[kMesajEnFazlaBayt];
    uint32_t kaynak = 0;
    int n = mesajAl(m, kaynak);
    while (n > 0) {
      mesajIsle(canta, m, n, kaynak, SDL_GetTicks());
      n = mesajAl(m, kaynak);
    }

    simdi = SDL_GetTicks();
    if (farkMs(simdi, sonSaniye) >= 1000) {
      sonSaniye = simdi;
      saniyeIsle(canta, simdi);
      ciz = true;
    }
    if (farkMs(simdi, sonKayit) >= 60000) {
      sonKayit = simdi;
      if (!canta.kaydet(simdi, kKayitDosyasi)) std::printf("Kayıt yazılamadı!\n");
    }
    if (ciz) {
      ekraniCiz(cizici, canta, secim, simdi);
      SDL_RenderPresent(cizici);
      ciz = false;
    }
  }

  canta.kaydet(SDL_GetTicks(), kKayitDosyasi);
  SDL_Quit();
  return 0;
}
