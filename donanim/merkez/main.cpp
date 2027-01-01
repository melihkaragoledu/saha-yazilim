// Merkezin programı (Raspberry Pi 4, 7" dokunmatik ekran). Kurulumu: KURULUM.md.
//
// Bilekliklerden gelen mesajlar (udp.h), renk ve
// sıra kararı (lib/haber/canta.h), kalıcı kayıt (dakikada bir kit.bin; yeni olayda eski
// olay olay_001.bin, olay_002.bin... olarak saklanır), ekran (ekran.h).
//
// Çalıştırma: ./merkez [normal yazı tipi] [kalın yazı tipi]
// Yazı tipi verilmezse Raspberry Pi'deki DejaVu yazı tipleri kullanılır. ESC ile ya da "Çıkış" düğmesiyle çıkılır.

#include <SDL.h>
#include <SDL_ttf.h>

#include <cstdio>

#include "ayar.h"  // kKitNo: cihazlardakiyle aynı dosya (donanim/ortak/ayar.h)
#include "canta.h"
#include "ekran.h"
#include "merkez.h"
#include "udp.h"
#include "yazici.h"

namespace {

// Programın çalıştığı klasörde. Program kapanıp açılınca (ya da elektrik kesilince)
// kazazedelerin kaydı buradan geri okunur.
const char* kKayitDosyasi = "kit.bin";

Canta canta(kKitNo);

// Ekranda "Yeni olay" onaylandı. Eski olay silinmez: önce arşiv dosyasına yazılır
// (bilgiler hariç: alerji, hastalık... kişisel sağlık bilgisidir)
// (olay_001.bin, olay_002.bin...), sonra kit boşalır ve boş kit kit.bin'e yazılır. Arşiv
// yazılamazsa hiçbir şey silinmez, sayfada hata yazılır.
void yeniOlayBaslat(EkranSecimi& secim, uint32_t simdi) {
  char ad[kDosyaAdiEnFazla];
  if (!arsivAdiBul(ad) || !canta.arsivle(simdi, ad)) {
    secim.arsivHatasi = true;
    std::printf("Arşiv yazılamadı: yeni olay başlamadı.\n");
    return;
  }
  canta.yeniOlay();
  if (!canta.kaydet(simdi, kKayitDosyasi)) std::printf("Kayıt yazılamadı!\n");
  secim.sayfa = MerkezSayfasi::Tablo;
  std::printf("Eski olay arşive yazıldı: %s\n", ad);
}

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
                                         SDL_WINDOWPOS_UNDEFINED, kMerkezEn, kMerkezBoy,
                                         SDL_WINDOW_FULLSCREEN_DESKTOP);
  SDL_Renderer* cizici = SDL_CreateRenderer(pencere, -1, 0);
  if (pencere == nullptr || cizici == nullptr) {
    std::printf("Ekran açılamadı: %s\n", SDL_GetError());
    return 1;
  }
  // Ekran ne boyda olursa olsun 1024 × 600 gibi çizilir; dokunulan yer de bu ölçüye çevrilir.
  SDL_RenderSetLogicalSize(cizici, kMerkezEn, kMerkezBoy);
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
        if (secim.cikis) bitti = true;
        if (secim.yazdir) {
          secim.yazdir = false;
          secim.yaziciSonucu = fisYazdir(canta, secim.kazazede, simdi, secim.deneme);
        }
        if (secim.yeniOlay) {
          secim.yeniOlay = false;
          yeniOlayBaslat(secim, simdi);
        }
        ciz = true;
      }
      olayVar = SDL_PollEvent(&olay) == 1;
    }

    // Ağdan gelenler.
    uint8_t m[kMesajEnFazlaBayt];
    int n = mesajAl(m);
    while (n > 0) {
      canta.mesajAl(m, n, SDL_GetTicks());
      n = mesajAl(m);
    }
    const int basilan = canta.dugmeAl();
    if (basilan >= 0) {
      bilekligeBasildi(secim, basilan, SDL_GetTicks());
      ciz = true;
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
