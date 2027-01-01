// Fiş: bir kazazedenin kâğıt çıktısı. 58 mm termal kâğıda sığar: 384 nokta en, siyah beyaz.
//
// İçinde ne var (karar, 2 Ocak 2027): kazazedenin numarası, rengi, yazdırıldığı andaki nabzı ve
// oksijeni, ölçümün başından beri nabız ve oksijen grafikleri, yaş grubu, olay, söyledikleri
// (alerji, hastalık...) ve QR. İsim yazılmaz. Tavsiye yazılmaz.
// Gerçek saat olmadığı için (bkz. kayit.h) yazdırılma saati elle yazılır, yeri boştur.
//
// Fiş iki parçadır; kâğıtta alt alta, tabletteki önizlemede yan yana durur. Önizlemeyi de
// kâğıda gidecek resmi de (yazici.h) aynı işlevler çizer: ekranda görünen basılır.

#pragma once

#include <SDL.h>

#include <cstdint>

#include "canta.h"

constexpr int kFisEn = 384;

// yaziTipleriniAc (ekran.h) çağırır. Döner: açıldı mı.
bool fisYaziTipleriniAc(const char* normal, const char* kalin);

// Parçaları sol üst köşesi (x, y) olacak şekilde çizer; zemini beyaz olmalı. Döner: boyu.
int fisUstCiz(SDL_Renderer* cizici, int x, int y, const Canta& canta, int k, uint32_t simdiMs,
              bool deneme);
int fisAltCiz(SDL_Renderer* cizici, int x, int y, const Canta& canta, int k, uint32_t simdiMs,
              bool deneme);
