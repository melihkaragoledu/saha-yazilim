// Simülatör programı: bir senaryoyu çalıştırır, olay günlüğünü ve ATT geldiğinde
// tabletin göstereceği QR metinlerini yazar.
//
// Kullanım: simulator [senaryo] [tohum] [html]
//   senaryo: deprem (varsayılan), okul, kalabalik, oncelik
//   tohum:   rastgele sayıların tohumu (varsayılan 1); aynı tohum aynı sonucu verir.
//   html:    verilirse QR resimleri bu dosyaya da çizilir (telefonla okutup denemek için).

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "kayit.h"
#include "qr.h"
#include "senaryolar.h"

// HTML sayfasının başı.
void sayfaBasi(FILE* f, const char* tarif, uint32_t tohum) {
  std::fprintf(f,
               "<!DOCTYPE html>\n<html lang=\"tr\">\n<head>\n<meta charset=\"utf-8\">\n"
               "<title>QR örnekleri</title>\n<style>\n"
               "body { font-family: sans-serif; margin: 2em; max-width: 60em; }\n"
               "svg { margin: 1em 2em 1em 0; vertical-align: top; }\n"
               "pre { background: #f4f4f4; padding: 1em; white-space: pre-wrap; }\n"
               "</style>\n</head>\n<body>\n"
               "<h1>ATT geldiğinde tabletin göstereceği QR'lar</h1>\n"
               "<p>Simülatör: %s (tohum %u).</p>\n"
               "<p>Her QR iki boyda çizildi: kenarı 5 cm ve 3 cm (beyaz kenar dahil). Ekranda "
               "boy yaklaşıktır; tam boy için yazdırın ya da cetvelle ölçün. Telefonun "
               "kamerasıyla okutun: QR'ın altındaki yazı görünmeli.</p>\n",
               tarif, static_cast<unsigned>(tohum));
}

// QR resmini SVG olarak çizer: her kare 1 birim, yan yana siyah kareler tek
// dikdörtgen; çevresinde 4 kare beyaz boşluk. mm: resmin kenarı, beyaz boşluk dahil.
void qrCiz(FILE* f, const uint8_t resim[], int mm) {
  const int kenar = qrcodegen_getSize(resim);
  const int tum = kenar + 8;
  std::fprintf(f,
               "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"-4 -4 %d %d\" "
               "width=\"%dmm\" height=\"%dmm\" shape-rendering=\"crispEdges\">\n"
               "<rect x=\"-4\" y=\"-4\" width=\"%d\" height=\"%d\" fill=\"#fff\"/>\n"
               "<path fill=\"#000\" d=\"",
               tum, tum, mm, mm, tum, tum);
  for (int y = 0; y < kenar; ++y) {
    int x = 0;
    while (x < kenar) {
      if (!qrcodegen_getModule(resim, x, y)) {
        ++x;
        continue;
      }
      const int bas = x;
      while (x < kenar && qrcodegen_getModule(resim, x, y)) ++x;
      std::fprintf(f, "M%d %dh%dv1h-%dz", bas, y, x - bas, x - bas);
    }
  }
  std::fprintf(f, "\"/>\n</svg>\n");
}

// Bir QR: başlık, boyu, iki boyda resmi ve altında yazısı.
void qrYaz(FILE* f, const char* baslik, const char* yazi) {
  static uint8_t resim[kQrResimBayt];
  std::fprintf(f, "<h2>%s</h2>\n", baslik);
  if (!qrResmiYap(yazi, resim)) {
    std::fprintf(f, "<p>QR resmi yapılamadı.</p>\n");
    return;
  }
  const int kenar = qrcodegen_getSize(resim);
  std::fprintf(f, "<p>%d bayt; %d × %d kare (QR sürüm %d)</p>\n",
               static_cast<int>(std::strlen(yazi)), kenar, kenar, (kenar - 17) / 4);
  qrCiz(f, resim, 50);
  qrCiz(f, resim, 30);
  std::fprintf(f, "<pre>");
  for (const char* c = yazi; *c != '\0'; ++c) {
    if (*c == '<') {
      std::fprintf(f, "&lt;");
    } else if (*c == '>') {
      std::fprintf(f, "&gt;");
    } else if (*c == '&') {
      std::fprintf(f, "&amp;");
    } else {
      std::fputc(*c, f);
    }
  }
  std::fprintf(f, "</pre>\n");
}

int main(int argc, char** argv) {
  const char* ad = "deprem";
  if (argc > 1) ad = argv[1];
  const std::vector<Senaryo> hepsi = senaryolar();
  const Senaryo* s = nullptr;
  for (const Senaryo& x : hepsi) {
    if (std::strcmp(x.ad, ad) == 0) s = &x;
  }
  if (s == nullptr) {
    std::printf("Senaryo yok: %s\nSenaryolar:", ad);
    for (const Senaryo& x : hepsi) std::printf(" %s", x.ad);
    std::printf("\n");
    return 1;
  }
  SimAyarlari ayar = s->ayar;
  if (argc > 2) ayar.tohum = static_cast<uint32_t>(std::strtoul(argv[2], nullptr, 10));
  FILE* html = nullptr;
  if (argc > 3) {
    html = std::fopen(argv[3], "w");
    if (html == nullptr) {
      std::printf("Dosya açılamadı: %s\n", argv[3]);
      return 1;
    }
    sayfaBasi(html, s->tarif, ayar.tohum);
  }

  Simulasyon sim(s->kazazedeler.data(), static_cast<int>(s->kazazedeler.size()), ayar);
  sim.calistir();

  std::printf("%s (tohum %u)\n\n", s->tarif, static_cast<unsigned>(ayar.tohum));
  char satir[200];
  for (const Olay& o : sim.olaylar()) {
    sim.olayYaz(o, satir, sizeof satir);
    std::printf("%s\n", satir);
  }

  const uint32_t t = sim.simdi();
  static char qr[3000];
  std::printf("\n===== Olay özeti QR'ı =====\n");
  int n = olayOzeti(sim.kit(), kKitBoyu, ayar.kitNo, t, qr, sizeof qr);
  std::printf("%s[%d bayt]\n", qr, n);
  if (html != nullptr) qrYaz(html, "Olay özeti", qr);
  for (int b = 0; b < kKitBoyu; ++b) {
    if (!kullanimda(sim.kit()[b], t)) continue;
    std::snprintf(satir, sizeof satir, "H%02d QR'ı (%s)", b + 1, sim.sahne(sim.sahneOf(b)).ad);
    std::printf("\n===== %s =====\n", satir);
    n = kazazedeMetni(sim.kit()[b], ayar.kitNo, b, t, qr, sizeof qr, kQrBuyuk);
    std::printf("%s[%d bayt]\n", qr, n);
    if (html != nullptr) qrYaz(html, satir, qr);
  }
  int bakilmayan = 0;
  for (int i = 0; i < sim.sahneAdedi(); ++i) {
    if (sim.bileklikOf(i) < 0) ++bakilmayan;
  }
  if (bakilmayan > 0) std::printf("\nBileklik takılamayan kazazede: %d\n", bakilmayan);
  if (html != nullptr) {
    std::fprintf(html, "</body>\n</html>\n");
    std::fclose(html);
  }
  return 0;
}
