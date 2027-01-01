// Merkezin deneme modu: bileklik olmadan ekranı görmek ve göstermek için.
//
// Ekrana simülatörün öncelik senaryosu gelir (sim/senaryolar.h): 10 sanal kazazede, bir sanal
// personel. Değerler gerçek ölçüm değildir; her sayfada ve QR'da "DENEME · ÖRNEK VERİ" yazar.
// Ağ açılmaz, gerçek kayıtlara dokunulmaz (kit.bin, olay_001.bin...): "Eski olaylar"
// sayfası için dört örnek olay geçici bir klasöre yazılır, kapanınca silinir.
//
// Olay boş tabloyla başlar, gerçek hızda ilerler, 25. dakikada (ATT geldi) durur.
//   - Tablodaki "DENEME" yazısına dokununca ya da sağ ok tuşuyla: 1 dakika ileri. Arada biri
//     için çağrı çıkarsa ("ÖNCELİKLİ KAZAZEDE H05") tam o anda durur, çağrı kaçmaz.
//   - Bakılacak kimse kalmayınca solda mavi "SIRADA: BİLGİ AL" kutusu çıkar: dokunulur, sorular
//     düğmelerle cevaplanır.
//   - Yeni olay → Evet: süren örnek olay arşive geçer, deneme baştan başlar.
//   - ESC: kapanır.
//
// Çalıştırma: sh donanim/merkez/deneme.sh

#include <SDL.h>
#include <SDL_ttf.h>

#include <stdlib.h>  // mkdtemp
#include <unistd.h>  // chdir, rmdir

#include <cstdio>
#include <optional>

#include "ayar.h"
#include "ekran.h"
#include "kayit.h"
#include "senaryolar.h"
#include "simulasyon.h"
#include "yazici.h"

namespace {

// std::optional: "Yeni olay"da deneme baştan kurulabilsin diye.
std::optional<Simulasyon> sim;

// 1 dakika ileri; bir kazazede için yeni çağrı çıkarsa o anda durur. İlk bakış çağrı
// sayılmaz: olayın başında her dakika olur.
void dakikaIleriAl() {
  EkranBilgisi once = sim->canta().ekranBilgisi(sim->simdi());
  for (int i = 0; i < 60; ++i) {
    sim->saniye();
    const EkranBilgisi e = sim->canta().ekranBilgisi(sim->simdi());
    const bool ayni = once.siraVar && once.siraKazazede == e.siraKazazede && once.sebep == e.sebep;
    if (e.siraVar && e.sebep != Sebep::IlkBakis && !ayni) return;
    once = e;
  }
}

void senaryoKur(const Senaryo& s) {
  SimAyarlari ayar = s.ayar;
  ayar.kitNo = kKitNo;
  sim.emplace(s.kazazedeler.data(), static_cast<int>(s.kazazedeler.size()), ayar);
}

void denemeBaslat() {
  senaryoKur(senaryolar()[3]);  // öncelik
}

bool arsiveYaz() {
  char ad[kDosyaAdiEnFazla];
  return arsivAdiBul(ad) && sim->canta().arsivle(sim->simdi(), ad);
}

// Geçici klasöre geçer, her senaryoyu sonuna kadar çalıştırıp arşive yazar.
bool ornekArsiv(char klasor[]) {
  if (mkdtemp(klasor) == nullptr || chdir(klasor) != 0) return false;
  for (const Senaryo& s : senaryolar()) {
    senaryoKur(s);
    while (!sim->bitti()) sim->saniye();
    if (!arsiveYaz()) return false;
  }
  return true;
}

void ornekArsiviSil(const char klasor[]) {
  static int no[kArsivEnFazla];
  const int n = arsivListele(no);
  for (int i = 0; i < n; ++i) {
    char ad[kDosyaAdiEnFazla];
    std::snprintf(ad, sizeof ad, "olay_%03d.bin", no[i]);
    std::remove(ad);
  }
  rmdir(klasor);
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
  char klasor[] = "/tmp/triyaj-deneme-XXXXXX";
  if (!ornekArsiv(klasor)) {  // gerçek kayıtların klasöründe devam edilmez
    std::printf("Geçici klasör açılamadı: %s\n", klasor);
    return 1;
  }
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
        if (secim.cikis) bitti = true;
        if (secim.yazdir) {
          secim.yazdir = false;
          secim.yaziciSonucu = fisYazdir(sim->canta(), secim.kazazede, sim->simdi(), secim.deneme);
        }
        if (secim.yeniOlay) {
          secim.yeniOlay = false;
          if (arsiveYaz()) {
            secim = EkranSecimi{};
            secim.deneme = true;
            denemeBaslat();
          } else {
            secim.arsivHatasi = true;
          }
        }
        ciz = true;
      }
      olayVar = SDL_PollEvent(&olay) == 1;
    }

    if (dakikaIleri) {
      dakikaIleriAl();
      secim.dokunmaMs = sim->simdi();  // atlanan dakika sayfayı kapatmasın
      ciz = true;
    }
    if (farkMs(SDL_GetTicks(), sonSaniye) >= 1000) {
      sonSaniye += 1000;
      sim->saniye();
      ciz = true;
    }
    if (ciz) {
      secim.attGeldi = sim->bitti();
      ekraniCiz(cizici, sim->canta(), secim, sim->simdi());
      SDL_RenderPresent(cizici);
      ciz = false;
    }
  }
  ornekArsiviSil(klasor);
  SDL_Quit();
  return 0;
}
