// Bilgiler. Kurallar bilgi.h dosyasının başında.

#include "bilgi.h"

#include <cstdio>

const SoruTanimi& soruTanimi(int soru) {
  static const SoruTanimi sorular[kSoruSayisi] = {
      {"Alerjisi var mı?", "Alerji", 7,
       {"Penisilin", "Ağrı kesici", "Başka ilaç", "Yiyecek", "Arı / böcek", "Lateks (eldiven)",
        "Diğer"}, true, true},
      {"Sürekli bir hastalığı var mı?", "Hastalık", 8,
       {"Şeker", "Yüksek tansiyon", "Kalp", "Astım / KOAH", "Epilepsi (sara)", "Böbrek",
        "Kanama hastalığı", "Diğer"}, true, true},
      {"Sürekli kullandığı ilaç var mı?", "Sürekli ilaç", 8,
       {"Kan sulandırıcı", "İnsülin", "Şeker hapı", "Tansiyon ilacı", "Kalp ilacı",
        "Astım ilacı", "Epilepsi ilacı", "Diğer"}, true, true},
      {"Şikâyeti ne?", "Şikâyeti", 9,
       {"Göğüs ağrısı", "Karın ağrısı", "Baş ağrısı", "Nefes darlığı", "Baş dönmesi", "Bulantı",
        "Kanama", "Uyuşma", "Diğer"}, true, true},
      {"Hamile mi?", "Hamilelik", 1, {"Hamile"}, false, true},
      {"En son ne zaman yemek yedi?", "Son yemek", 3,
       {"2 saatten az", "2-6 saat önce", "6 saatten fazla"}, false, false},
  };
  return sorular[soru];
}

void secenekDokun(Bilgi& b, int soru, int secenek, uint32_t simdiMs) {
  const SoruTanimi& t = soruTanimi(soru);
  if (secenek < 0 || secenek >= t.adet) return;
  SoruCevabi& c = b.cevap[soru];
  const bool yeni = !c.secili[secenek];
  if (!t.cok) {
    for (int i = 0; i < t.adet; ++i) c.secili[i] = false;  // tek seçilir: eskisi kalkar
  }
  c.secili[secenek] = yeni;
  c.durum = SoruDurumu::Sorulmadi;
  for (int i = 0; i < t.adet; ++i) {
    if (c.secili[i]) c.durum = SoruDurumu::Secildi;
  }
  b.zamanMs = simdiMs;
}

void durumDokun(Bilgi& b, int soru, SoruDurumu d, uint32_t simdiMs) {
  SoruCevabi& c = b.cevap[soru];
  const bool ayni = c.durum == d;
  c = SoruCevabi{};
  if (!ayni) c.durum = d;
  b.zamanMs = simdiMs;
}

void konusmaYaz(Bilgi& b, bool konusuyor, uint32_t simdiMs) {
  b.konusma = konusuyor ? Konusma::Evet : Konusma::Hayir;
  b.bitti = !konusuyor;
  b.zamanMs = simdiMs;
}

void cevapYazisi(const Bilgi& b, int soru, char* s, int boyut) {
  const SoruCevabi& c = b.cevap[soru];
  switch (c.durum) {
    case SoruDurumu::Yok: std::snprintf(s, boyut, "Yok"); return;
    case SoruDurumu::Bilmiyor: std::snprintf(s, boyut, "Bilmiyor"); return;
    case SoruDurumu::Sorulmadi: std::snprintf(s, boyut, "sorulmadı"); return;
    default: break;
  }
  const SoruTanimi& t = soruTanimi(soru);
  int yer = 0;
  s[0] = '\0';
  for (int i = 0; i < t.adet; ++i) {
    if (!c.secili[i] || yer >= boyut) continue;
    yer += std::snprintf(s + yer, boyut - yer, "%s%s", yer > 0 ? ", " : "", t.secenek[i]);
  }
}

bool cevapVar(const Bilgi& b) {
  for (int i = 0; i < kSoruSayisi; ++i) {
    if (b.cevap[i].durum != SoruDurumu::Sorulmadi) return true;
  }
  return false;
}

bool alerjiVar(const Bilgi& b) {
  return b.cevap[static_cast<int>(Soru::Alerji)].durum == SoruDurumu::Secildi;
}
