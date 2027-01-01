#include "yazici.h"

#include <SDL.h>

namespace {

// En uzun fiş bundan kısadır (iki parça da en dolu hâlinde); artan yer kesilir.
constexpr int kEnUzunFis = 1800;

// Yazıcı henüz belli değil: bağlantısı seçilince burada yazılacak.
bool yaziciyaGonder(const FisResmi&) { return false; }

}  // namespace

bool fisResmiYap(const Canta& canta, int k, uint32_t simdiMs, bool deneme, FisResmi& resim) {
  SDL_Surface* yuzey =
      SDL_CreateRGBSurfaceWithFormat(0, kFisEn, kEnUzunFis, 32, SDL_PIXELFORMAT_RGB888);
  if (yuzey == nullptr) return false;
  SDL_Renderer* cizici = SDL_CreateSoftwareRenderer(yuzey);
  if (cizici == nullptr) {
    SDL_FreeSurface(yuzey);
    return false;
  }
  SDL_SetRenderDrawColor(cizici, 255, 255, 255, 255);
  SDL_RenderClear(cizici);
  int boy = fisUstCiz(cizici, 0, 0, canta, k, simdiMs, deneme);
  boy += fisAltCiz(cizici, 0, boy, canta, k, simdiMs, deneme);
  SDL_RenderPresent(cizici);

  resim.boy = boy;
  resim.bitler.assign(static_cast<size_t>(boy) * kFisSatirBayt, 0);
  const uint8_t* bayt = static_cast<const uint8_t*>(yuzey->pixels);
  for (int y = 0; y < boy; ++y) {
    const uint32_t* satir = reinterpret_cast<const uint32_t*>(bayt + y * yuzey->pitch);
    for (int x = 0; x < kFisEn; ++x) {
      if ((satir[x] & 255) >= 128) continue;  // gri tonlu resim: bir renk yeter
      resim.bitler[y * kFisSatirBayt + x / 8] |= 128 >> (x % 8);
    }
  }
  SDL_DestroyRenderer(cizici);
  SDL_FreeSurface(yuzey);
  return true;
}

const char* fisYazdir(const Canta& canta, int k, uint32_t simdiMs, bool deneme) {
  FisResmi resim;
  if (!fisResmiYap(canta, k, simdiMs, deneme, resim)) return "Fiş hazırlanamadı";
  if (!yaziciyaGonder(resim)) return "Yazıcı bağlı değil";
  return "Yazıcıya gönderildi";
}
