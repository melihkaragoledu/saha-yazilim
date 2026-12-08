#include "desen.h"

bool desenAcik(const int desen[], int32_t gecenMs) {
  if (gecenMs < 0) return false;
  int32_t bas = 0;   // sıradaki parçanın başladığı an
  bool acik = true;  // parçalar sırayla açık, kapalı, açık...
  for (int i = 0; desen[i] != 0; ++i) {
    if (gecenMs < bas + desen[i]) return acik;
    bas += desen[i];
    acik = !acik;
  }
  return false;  // desen bitti
}

int desenSuresi(const int desen[]) {
  int sure = 0;
  for (int i = 0; desen[i] != 0; ++i) sure += desen[i];
  return sure;
}

bool BileklikIsigi::yanipSonuyor(uint32_t simdiMs) const {
  return mesajGeldi_ && static_cast<int32_t>(simdiMs - bitisMs_) < 0;
}

void BileklikIsigi::yanipSon(uint32_t simdiMs) {
  if (!yanipSonuyor(simdiMs)) basMs_ = simdiMs;  // sönmüştü: baştan başlar
  bitisMs_ = simdiMs + static_cast<uint32_t>(kYanipSonSureMs);
  mesajGeldi_ = true;
}

bool BileklikIsigi::yanik(uint32_t simdiMs) const {
  if (!yanipSonuyor(simdiMs)) return false;
  const int32_t gecen = static_cast<int32_t>(simdiMs - basMs_);
  return gecen % (kIsikYanikMs + kIsikSonukMs) < kIsikYanikMs;
}
