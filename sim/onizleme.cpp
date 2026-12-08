// Kol ünitesi ekranının önizlemesi: kol ünitesinin sayfalarını ekranda görünecekleri gibi
// bir HTML dosyasına çizer ve yazıların ekrana sığıp sığmadığına bakar. Ekran gelmeden
// yazıları ve yerleşimi denemek, danışmana ve jüriye göstermek için.
//
// Kullanım: onizleme [html] [en] [boy]
//   html:    çizilecek dosya (varsayılan ornekler/ekran_onizleme.html)
//   en, boy: ekranın pikseli (varsayılan 480 320)
//
// Ekran henüz belli değil. Çizim şu varsayımlarla yapılır (öneri; ekran belli olunca
// değiştirilir):
//   - Ekran yatay: uzun kenarı kol boyunca. Personel kolunu önünde tutunca yazı soldan sağa.
//   - Dokunmatik ekran: düğmeler ekranın altında, iki sütun.
//   - Harfler ekran kütüphanelerinin çoğunda olan 6 × 8 piksellik yazı tipiyle, büyütülerek
//     yazılır: başlık 3 kat (18 × 24 piksel), satırlar ve düğmeler 2 kat (12 × 16). Bütün
//     harfler aynı genişlikte; Türkçe harfler de 1 harf.
//   - QR sayfasında QR solda, ekranın boyu kadar (beyaz kenarı dahil). Başlık 2 kat;
//     başlık, yazılar ve düğmeler sağdaki sütunda.
// Sığmayan yazı ekranda kesik çizilir ve kesikli çerçeveyle işaretlenir. Sayfanın sonunda
// ve programın çıktısında listelenir.
//
// Kol ünitesine mesajlar gerçekteki gibi gelir (mesaj.h). Çanta yok: ekran bilgisini, QR
// parçalarını ve test değerlerini bu program gönderir. Kol ünitesinin çantaya gönderdiği
// mesajlar atılır.

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "kol.h"

namespace {

constexpr int kKit = 7;
constexpr int kKenar = 8;      // ekranın kenarındaki ve kutular arasındaki boşluk, piksel
constexpr int kHarfEn = 6;     // temel yazı tipinin bir harfi: 6 × 8 piksel
constexpr int kHarfBoy = 8;
constexpr int kSatirAra = 24;  // iki satırın başları arası: 16 piksel harf, 8 piksel boşluk

int ekranEn = 480;
int ekranBoy = 320;
FILE* html = nullptr;

KolUnitesi kol(kKit);
uint32_t simdi = 0;
EkranBilgisi son;       // çantanın gönderdiği son ekran bilgisi
int qrMetinNo = 0;
bool dugmeYok = false;  // önizlemenin basmak istediği bir düğme ekranda yoktu
int ekranNo = 0;        // çizilen ekran sayısı
int cakisan = 0;        // yazıları düğmelerin altında kalan ekran sayısı

// Sığmayan bir yazı.
struct Sigmayan {
  int ekran = 0;         // kaçıncı ekran
  const char* yer = "";  // "başlık", "satır 2", "düğme"
  char yazi[kSatirBoyu] = {};
  int harf = 0;          // yazının harf sayısı
  int sigan = 0;         // o yere sığan harf sayısı
};
constexpr int kSigmayanEnFazla = 200;
Sigmayan sigmayanlar[kSigmayanEnFazla];
int sigmayanSayisi = 0;

// Örnek QR metinleri (README'deki örnekler). Gerçek QR'lar: ornekler/qr_ornek.html.
const char* kOrnekOzet =
    "TRİYAJ · KİT 007 · ATT sırası\n"
    "5 kazazede: 1 kırmızı, 2 sarı, 1 yeşil, 1 belirsiz\n"
    "H04 KIRMIZI* N yok Nb ? %? B ?\n"
    "H06 BELİRSİZ N ? Nb ? %? B ?\n"
    "H02 SARI! N 32 Nb 124 %91 B uyar\n"
    "H05 çocuk SARI N 30 Nb 150 %95 B V\n"
    "H01 YEŞİL N 16 Nb 88 %98 B uyar\n"
    "N nefes/dk, Nb nabız/dk, % SpO2, B bilinç (komutaya uyar/uymaz; çocuk, bebek: AVPU)\n"
    "! kritik değer, * nefesi durmuştu, ? bilinmiyor\n";
const char* kOrnekKazazede =
    "TRİYAJ · 007-H01 · yetişkin\n"
    "SARI · normal dışı: nefes hızı\n"
    "! Kritik değer: nefes hızı\n"
    "Nefes 32/dk · Nabız 124/dk · SpO2 %91\n"
    "Bilinç: komutaya uyuyor\n"
    "Son ziyaret 4 dk önce\n"
    "Göz (son 10 dk): 30 ölçüm, hareket görülen 4\n"
    "Maske sıcaklığı 34,1 °C (deri)\n"
    "Öykü: enkaz altında kalma\n"
    "Son 30 dk, soldan sağa (· ölçüm yok):\n"
    "Nefes ▁▁▁▁▂▂▂▂▃▃▃▃▄▄▄▄·▅▅▅▆▆▆▆▇▇▇▇██ 18-32\n"
    "Nabız ▁▁▁▁▁▂▂▂▂▃▃▃▃▄▄▄▄▅▅▅▅▆▆▆▆▇▇▇▇█ 94-123\n"
    "SpO2 █▆▆▆▆▆▅▅▅▅▅▄▄▄▄▄▃▃▃▃▃▂▂▂▂▂▁▁▁▁ 91-97\n"
    "Renk YYYYYYSSSSSSSSSSSSSSSSSSSSSSSS (K kırmızı, S sarı, Y yeşil, ? belirsiz)\n"
    "Kayıt: 34 dk\n";

// --- Kol ünitesine gelen mesajlar ve personelin düğmeleri ---

void ekranGonder(const EkranBilgisi& e) {
  son = e;
  uint8_t m[kMesajEnFazlaBayt];
  kol.mesajAl(m, ekranMesaji(kKit, e, m), simdi);
}

// Saniyeler geçer: çanta her saniye son ekran bilgisini yeniden gönderir.
void bekle(int saniye) {
  uint8_t m[kMesajEnFazlaBayt];
  for (int i = 0; i < saniye; ++i) {
    simdi += 1000;
    kol.mesajAl(m, ekranMesaji(kKit, son, m), simdi);
    kol.saniye(simdi, m);
  }
}

void qrGonder(int kazazede, const char* yazi) {
  const int n = static_cast<int>(std::strlen(yazi));
  uint8_t m[kMesajEnFazlaBayt];
  for (int p = 0; p < qrParcaSayisi(n); ++p) {
    kol.mesajAl(m, qrParcaMesaji(kKit, kazazede, qrMetinNo, yazi, n, p, m), simdi);
  }
  qrMetinNo++;
}

void degerGonder(int kazazede, const Degerler& d) {
  uint8_t m[kMesajEnFazlaBayt];
  kol.mesajAl(m, degerMesaji(kKit, kazazede, d, m), simdi);
}

// Personel yazısı verilen düğmeye basar.
void bas(const char* dugme) {
  const Gorunum& g = kol.gorunum();
  for (int i = 0; i < g.dugmeSayisi; ++i) {
    if (std::strcmp(g.dugme[i], dugme) == 0) {
      uint8_t m[kMesajEnFazlaBayt];
      kol.dugmeBas(i, simdi, m);
      return;
    }
  }
  std::printf("Düğme yok: %s\n", dugme);
  dugmeYok = true;
}

// --- Çizim ---

// HTML'de özel anlamı olan harfleri kaçırarak yazar.
void yaziYaz(const char* yazi) {
  for (const char* c = yazi; *c != '\0'; ++c) {
    if (*c == '<') {
      std::fputs("&lt;", html);
    } else if (*c == '>') {
      std::fputs("&gt;", html);
    } else if (*c == '&') {
      std::fputs("&amp;", html);
    } else {
      std::fputc(*c, html);
    }
  }
}

// Yazının harf sayısı. Yazılar UTF-8: Türkçe harfler 2 bayt ama 1 harf. Bir harfin ilk
// baytı 10xxxxxx biçiminde değildir; yalnız ilk baytlar sayılır.
int harfSayisi(const char* yazi) {
  int n = 0;
  for (const char* c = yazi; *c != '\0'; ++c) {
    if ((static_cast<unsigned char>(*c) & 0xC0) != 0x80) ++n;
  }
  return n;
}

const char* zeminRengi(Renk r) {
  switch (r) {
    case Renk::Kirmizi: return "#c62828";
    case Renk::Sari: return "#f9a825";
    case Renk::Yesil: return "#2e7d32";
    default: return "#616161";  // gri: renk belli değil
  }
}

// Zeminin üstündeki yazının rengi: sarıda siyah, diğerlerinde beyaz (okunaklı olsun diye).
const char* yaziRengi(Renk r) {
  if (r == Renk::Sari) return "#000";
  return "#fff";
}

const char* titresimYazisi(Titresim t) {
  switch (t) {
    case Titresim::IkiKisa: return "araları uzun iki kısa titreşim";
    case Titresim::Kisa: return "bir titreşim";
    case Titresim::Acil: return "acil titreşim (araları kısa altı kısa titreşim)";
    default: return "";
  }
}

// Yazıyı x, y'deki en genişliğindeki kutuya, kat büyüklüğünde çizer; ortala: kutunun
// ortasına. Sığmayan yazı kutunun kenarında kesilir, kesikli çerçeveyle işaretlenir ve
// listeye eklenir.
void yaziCiz(const char* yazi, int x, int y, int en, int kat, bool ortala, const char* renk,
             const char* yer) {
  if (yazi[0] == '\0') return;
  const int harf = harfSayisi(yazi);
  const int sigan = en / (kHarfEn * kat);
  const int genislik = harf * kHarfEn * kat;  // yazının pikseli
  const int boy = kHarfBoy * kat;
  int bas = 0;
  if (ortala && harf <= sigan) bas = (en - genislik) / 2;
  // İç içe svg kutunun dışına taşanı keser. Harflerin noktası ve kuyruğu için kutunun
  // üstünde ve altında 2 kat yer var. textLength her harfi tam 6 kat genişliğe getirir.
  std::fprintf(html,
               "<svg x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\"><text x=\"%d\" y=\"%d\" "
               "font-size=\"%d\" textLength=\"%d\" lengthAdjust=\"spacingAndGlyphs\" "
               "fill=\"%s\">",
               x, y - 2 * kat, en, boy + 4 * kat, bas, 9 * kat, 9 * kat, genislik, renk);
  yaziYaz(yazi);
  std::fprintf(html, "</text></svg>\n");
  if (harf <= sigan) return;
  // Kesikli çerçeve: beyaz üstüne siyah, her zeminde görünsün diye.
  std::fprintf(html,
               "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"none\" stroke=\"#fff\" "
               "stroke-width=\"3\"/><rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" "
               "fill=\"none\" stroke=\"#000\" stroke-width=\"3\" stroke-dasharray=\"6 4\"/>\n",
               x - 2, y - 2, en + 4, boy + 4, x - 2, y - 2, en + 4, boy + 4);
  if (sigmayanSayisi < kSigmayanEnFazla) {
    Sigmayan& s = sigmayanlar[sigmayanSayisi++];
    s.ekran = ekranNo;
    s.yer = yer;
    std::snprintf(s.yazi, sizeof s.yazi, "%s", yazi);
    s.harf = harf;
    s.sigan = sigan;
  }
}

// QR'ı sol üst köşeye çizer: her kare kare × kare piksel, çevresinde 4 kare beyaz boşluk.
// Yan yana siyah kareler tek dikdörtgen.
void qrCiz(int kare) {
  const int kenar = kol.qrKenar();
  const int tum = (kenar + 8) * kare;
  std::fprintf(html, "<rect width=\"%d\" height=\"%d\" fill=\"#fff\"/>\n", tum, tum);
  std::fprintf(html,
               "<svg x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\" "
               "shape-rendering=\"crispEdges\"><path fill=\"#000\" d=\"",
               4 * kare, 4 * kare, kenar * kare, kenar * kare, kenar, kenar);
  for (int y = 0; y < kenar; ++y) {
    int x = 0;
    while (x < kenar) {
      if (!kol.qrSiyah(x, y)) {
        ++x;
        continue;
      }
      const int bas = x;
      while (x < kenar && kol.qrSiyah(x, y)) ++x;
      std::fprintf(html, "M%d %dh%dv1h-%dz", bas, y, x - bas, x - bas);
    }
  }
  std::fprintf(html, "\"/></svg>\n");
}

// Kol ünitesinin şu anki ekranını çizer; altına adını, açıklamasını ve titreşimi yazar.
void ekranCiz(const char* ad, const char* aciklama) {
  ++ekranNo;
  const Gorunum& g = kol.gorunum();

  // QR sayfasında QR solda; başlık, yazılar ve düğmeler sağdaki dar sütunda.
  const bool qrVar = g.sayfa == Sayfa::Qr && kol.qrKenar() > 0;
  int kare = 0;  // bir QR karesinin pikseli
  int solX = kKenar;
  int baslikKat = 3;
  int sutun = 2;  // düğme sütunu
  if (qrVar) {
    kare = ekranBoy / (kol.qrKenar() + 8);
    solX = (kol.qrKenar() + 8) * kare + kKenar;
    baslikKat = 2;
    sutun = 1;
  }
  const int en = ekranEn - solX - kKenar;  // yazıların eni
  const char* renk = yaziRengi(g.renk);

  std::fprintf(html,
               "<figure>\n<svg viewBox=\"0 0 %d %d\" width=\"%d\" height=\"%d\" "
               "font-family=\"Consolas, 'DejaVu Sans Mono', monospace\">\n"
               "<rect width=\"%d\" height=\"%d\" fill=\"%s\"/>\n",
               ekranEn, ekranBoy, ekranEn, ekranBoy, ekranEn, ekranBoy, zeminRengi(g.renk));
  if (qrVar) qrCiz(kare);

  // Başlık ve üç satır.
  int y = kKenar;
  yaziCiz(g.baslik, solX, y, en, baslikKat, false, renk, "başlık");
  y += kHarfBoy * baslikKat + 12;
  const char* satirlar[3] = {g.satir1, g.satir2, g.satir3};
  const char* yerler[3] = {"satır 1", "satır 2", "satır 3"};
  for (int i = 0; i < 3; ++i) {
    yaziCiz(satirlar[i], solX, y, en, 2, false, renk, yerler[i]);
    y += kSatirAra;
  }
  const int yaziSonu = y - kSatirAra + 2 * kHarfBoy;  // üçüncü satırın altı

  // Düğmeler ekranın altında, sıra sıra. Boyu ekranın beşte biri: eldivenle basılsın.
  const int dugmeBoy = ekranBoy / 5;
  const int dugmeEn = (en - (sutun - 1) * kKenar) / sutun;
  const int sira = (g.dugmeSayisi + sutun - 1) / sutun;  // düğme sırası sayısı
  const int dugmeUstu = ekranBoy - sira * (dugmeBoy + kKenar);
  for (int i = 0; i < g.dugmeSayisi; ++i) {
    const int dx = solX + (i % sutun) * (dugmeEn + kKenar);
    const int dy = dugmeUstu + (i / sutun) * (dugmeBoy + kKenar);
    std::fprintf(html,
                 "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" rx=\"6\" fill=\"#fff\" "
                 "stroke=\"#000\" stroke-width=\"2\"/>\n",
                 dx, dy, dugmeEn, dugmeBoy);
    yaziCiz(g.dugme[i], dx + kKenar, dy + (dugmeBoy - 2 * kHarfBoy) / 2, dugmeEn - 2 * kKenar,
            2, true, "#000", "düğme");
  }
  std::fprintf(html, "</svg>\n");

  // Altındaki açıklama.
  std::fprintf(html, "<figcaption><b>%d. ", ekranNo);
  yaziYaz(ad);
  std::fprintf(html, "</b><br>");
  yaziYaz(aciklama);
  const char* titresim = titresimYazisi(kol.titresimAl());
  if (titresim[0] != '\0') std::fprintf(html, "<br>Kol ünitesi: %s.", titresim);
  for (int i = 0; i < sigmayanSayisi; ++i) {
    const Sigmayan& s = sigmayanlar[i];
    if (s.ekran != ekranNo) continue;
    std::fprintf(html, "<br><span class=\"sigmiyor\">Sığmıyor: %s, %d harf (yer %d).</span>",
                 s.yer, s.harf, s.sigan);
  }
  if (sira > 0 && yaziSonu > dugmeUstu) {
    std::fprintf(html, "<br><span class=\"sigmiyor\">Yazılar düğmelerin altında kalıyor.</span>");
    std::printf("  %d. %s: yazılar düğmelerin altında kalıyor\n", ekranNo, ad);
    cakisan++;
  }
  std::fprintf(html, "</figcaption>\n</figure>\n");
}

void sayfaBasi() {
  std::fprintf(html,
               "<!DOCTYPE html>\n<html lang=\"tr\">\n<head>\n<meta charset=\"utf-8\">\n"
               "<title>Kol ünitesi ekranı önizleme</title>\n<style>\n"
               "body { font-family: sans-serif; margin: 2em; }\n"
               "p, table { max-width: 60em; }\n"
               "figure { display: inline-block; vertical-align: top; margin: 0 2em 2em 0; "
               "width: %dpx; }\n"
               "figure > svg { outline: 1px solid #000; }\n"
               ".sigmiyor { color: #b00020; }\n"
               "table { border-collapse: collapse; }\n"
               "td, th { border: 1px solid #999; padding: 0.3em 0.6em; text-align: left; }\n"
               "</style>\n</head>\n<body>\n"
               "<h1>Kol ünitesi ekranının önizlemesi</h1>\n",
               ekranEn);
  std::fprintf(html,
               "<p>Kol ünitesinin sayfaları, kol ünitesinin yazılımından (lib/kol) alındı: "
               "yazılar ve düğmeler cihazdakiyle aynı. Ekran henüz belli değil; çizim şu "
               "varsayımlarla yapıldı (öneri):</p>\n<ul>\n"
               "<li>Ekran %d × %d piksel, yatay: uzun kenarı kol boyunca. Çizimde her nokta "
               "ekranın bir pikseli; gerçek ekran daha küçük.</li>\n"
               "<li>Dokunmatik: düğmeler ekranın altında, iki sütun; boyu ekranın beşte biri "
               "(eldivenle basılsın diye).</li>\n"
               "<li>Harfler 6 × 8 piksellik temel yazı tipiyle, büyütülerek: başlık 3 kat "
               "(18 × 24), satırlar ve düğmeler 2 kat (12 × 16). Bu ekranda başlığa %d, "
               "satıra %d, düğmeye %d harf sığar.</li>\n"
               "<li>QR sayfasında QR solda, ekranın boyu kadar; başlık, yazılar ve düğmeler "
               "sağdaki sütunda (başlık 2 kat).</li>\n"
               "<li>Zemin kazazedenin rengi; renk belli değilse gri. QR'lar README'deki örnek "
               "metinlerden; gerçek QR'lar ornekler/qr_ornek.html dosyasında.</li>\n</ul>\n"
               "<p>Sığmayan yazı kesik çizildi ve kesikli çerçeveyle işaretlendi; liste "
               "sayfanın sonunda.</p>\n",
               ekranEn, ekranBoy, (ekranEn - 2 * kKenar) / (3 * kHarfEn),
               (ekranEn - 2 * kKenar) / (2 * kHarfEn),
               ((ekranEn - 3 * kKenar) / 2 - 2 * kKenar) / (2 * kHarfEn));
}

void sayfaSonu(const char* dosya) {
  std::fprintf(html, "<h2>Sığmayan yazılar</h2>\n<p>%d ekran çizildi; %d yazı sığmıyor.</p>\n",
               ekranNo, sigmayanSayisi);
  std::printf("Ekran %d × %d piksel: %d ekran çizildi (%s).\nSığmayan yazı: %d\n", ekranEn,
              ekranBoy, ekranNo, dosya, sigmayanSayisi);
  if (sigmayanSayisi > 0) {
    std::fprintf(html, "<table>\n<tr><th>Ekran</th><th>Yer</th><th>Harf</th><th>Sığan</th>"
                       "<th>Yazı</th></tr>\n");
  }
  for (int i = 0; i < sigmayanSayisi; ++i) {
    const Sigmayan& s = sigmayanlar[i];
    std::fprintf(html, "<tr><td>%d</td><td>%s</td><td>%d</td><td>%d</td><td>", s.ekran, s.yer,
                 s.harf, s.sigan);
    yaziYaz(s.yazi);
    std::fprintf(html, "</td></tr>\n");
    std::printf("  %d. ekran, %s: %d harf, sığan %d: %s\n", s.ekran, s.yer, s.harf, s.sigan,
                s.yazi);
  }
  if (sigmayanSayisi > 0) std::fprintf(html, "</table>\n");
  std::fprintf(html, "</body>\n</html>\n");
}

// --- Sayfalar: bir olayda sırayla görülebilecekleri gibi ---

void sayfalar() {
  ekranCiz("Bağlantı yok", "Kol ünitesi açıldı, çantadan bilgi gelmedi (ya da 5 saniyedir "
                           "gelmiyor).");

  EkranBilgisi e;
  ekranGonder(e);
  ekranCiz("Bekle", "Kit yeni açıldı: henüz kazazede yok.");

  e.siraVar = true;
  e.siraKazazede = -1;
  e.sebep = Sebep::YeniKazazede;
  ekranGonder(e);
  ekranCiz("Git: yeni kazazede", "Personel boş bir bilekliği yeni kazazedeye takar, "
                                 "düğmesine basar; ziyaret başlar.");

  // H-01'in ilk ziyareti (yetişkin). Personel cevabına basınca çanta sıradaki soruyu
  // gönderir; soru personel cevaplamadan değişirse kol ünitesi titreşir.
  e.siraVar = false;
  e.ziyaretKazazede = 0;
  e.kullanilan = 1;
  e.ekran = Ekran::Tur;
  ekranGonder(e);
  ekranCiz("Soru: yaş grubu", "Ziyaretin ilk sorusu.");
  bas("Yetişkin");
  e.ekran = Ekran::SensorTak;
  ekranGonder(e);
  ekranCiz("Soru: sensörleri tak", "İki sensörden de okuma gelince ekran kendiliğinden geçer.");
  e.ekran = Ekran::Komuta;
  ekranGonder(e);
  ekranCiz("Soru: bilinç (yetişkin)", "Sensörler okumaya başladı, soru kendiliğinden geçti. "
                                      "Yetişkinde tek soru: komuta uyuyor mu?");
  bas("Evet");
  e.ekran = Ekran::MaskeTak;
  e.karar.renk = Renk::Sari;
  ekranGonder(e);
  ekranCiz("Soru: göz maskesi", "Bilinç sorularından sonra. Renk belli oldu: zemin sarı.");
  e.ekran = Ekran::Olcuyor;
  ekranGonder(e);
  ekranCiz("Soru: ölçülüyor", "Maskeden okuma geldi, soru kendiliğinden geçti. Soru kalmadı; "
                              "sensörden değer bekleniyor.");

  // Menü ve öykü, ziyaret sürerken.
  bas("Menü");
  ekranCiz("Menü (ziyarette)", "Ziyaretin her sorusunda açılabilir.");
  bas("Öykü");
  bas("İşaretle");
  ekranCiz("Öykü", "Kazazedenin başına gelen; ATT için QR'a girer. \"Sonraki\" ile beş "
                   "öykü sırayla gelir.");
  bas("Sonraki");
  bas("Sonraki");
  bas("Sonraki");
  ekranCiz("Öykü (en uzun yazı)", "Beş öykünün en uzunu.");
  bas("Tamam");

  // Ziyaret sürerken H-08 kırmızıya döner.
  e.siraVar = true;
  e.siraKazazede = 7;
  e.sebep = Sebep::Kotulesti;
  e.siraRenk = Renk::Kirmizi;
  e.kullanilan = 1 + 2 + 4 + 32 + 128 + 512;  // H-01, H-02, H-03, H-06, H-08, H-10
  ekranGonder(e);
  ekranCiz("Uyarı", "Ziyaret sürerken başka bir kazazede kırmızıya döndü. Uyarı her "
                    "sayfanın önüne geçer.");
  bas("Git");
  e.ekran = Ekran::Bitti;  // çanta ziyareti bitirdi, girilenler kayda yazıldı
  ekranGonder(e);
  ekranCiz("Git: kötüleşen kazazede", "Personel \"Git\" dedi. H-08'in bilekliği yanıp söner.");

  // Gidilecek kazazedenin öteki sebepleri.
  e.sebep = Sebep::KritikDeger;
  e.siraKazazede = 9;
  e.siraRenk = Renk::Sari;
  ekranGonder(e);
  ekranCiz("Git: kritik değer", "Sarı ama bir değeri kritik.");
  e.sebep = Sebep::IlkBakis;
  e.siraKazazede = 1;
  e.siraRenk = Renk::Belirsiz;
  ekranGonder(e);
  ekranCiz("Git: ilk bakış", "Bileklik takıldı ama ilk bakış yarıda kaldı.");

  // H-02'nin ziyareti (çocuk): bilinç AVPU'nun üç sorusuyla.
  e.siraVar = false;
  e.ziyaretKazazede = 1;
  e.karar.renk = Renk::Belirsiz;
  e.ekran = Ekran::AvpuGoz;
  ekranGonder(e);
  ekranCiz("Soru: bilinç 1/3 (çocuk, bebek)", "AVPU: gözleri açık mı? \"Evet\" derse bilinç "
                                              "sorusu biter.");
  bas("Hayır");
  e.ekran = Ekran::AvpuSes;
  ekranGonder(e);
  ekranCiz("Soru: bilinç 2/3 (çocuk, bebek)", "AVPU: sese tepki veriyor mu?");
  bas("Hayır");
  e.ekran = Ekran::AvpuAgri;
  ekranGonder(e);
  ekranCiz("Soru: bilinç 3/3 (çocuk, bebek)", "AVPU: ağrıya uygun tepki veriyor mu?");
  bas("Evet");
  e.ekran = Ekran::Bitti;  // maske zaten takılıydı: ziyaret bitti
  e.karar.renk = Renk::Sari;

  e.siraVar = true;
  e.sebep = Sebep::Sensor;
  e.siraKazazede = 2;
  e.siraRenk = Renk::Yesil;
  ekranGonder(e);
  ekranCiz("Git: sensör", "Bir sensör yerinden çıktı ya da okumuyor.");
  e.sebep = Sebep::Bilinc;
  e.siraKazazede = 5;
  ekranGonder(e);
  ekranCiz("Git: bilinç zamanı", "Bilinci yeniden sorma zamanı geldi (yeşilde 15 dakikada bir).");

  // Gidilecek kazazede yok.
  e.siraVar = false;
  e.ziyaretKazazede = 1;
  e.karar.renk = Renk::Sari;
  e.kalanSn = 240;
  ekranGonder(e);
  ekranCiz("Bekle", "Son ziyaretin sonucu ve sıradaki bilinç sorusuna kalan süre.");
  bas("Bakılmamış var");
  ekranCiz("Bekle: bakılmamış var", "Personel bileklik takılmamış kazazede gördü; çanta bunu "
                                    "kayda yazar. Düğmeye yeniden basılınca kalkar.");
  bas("Menü");
  ekranCiz("Menü (ziyaret yok)", "Ziyaret yokken test modu açılabilir.");

  // Test modu: mankende deney.
  bas("Test modu");
  ekranCiz("Test modu: başladı", "Kullanımdaki ilk bilekliğin kazazedesi; \"Sonraki\" ile "
                                 "diğeri.");
  bekle(2);
  Degerler d;
  degerGonder(0, d);
  ekranCiz("Test modu: sensör yok", "Sensörler takılmadı (en uzun durum yazısı).");
  bekle(3);
  d.renk = Renk::Yesil;
  d.nabiz = 90;
  d.spo2 = 98;
  d.nefesHizi = 16;
  d.nefesAliyor = Cevap::Evet;
  d.bileklik = SensorDurumu::Gecerli;
  d.solunum = SensorDurumu::Gecerli;
  degerGonder(0, d);
  bas("Sıfırla");
  bekle(23);
  d.renk = Renk::Kirmizi;
  d.nefesAliyor = Cevap::Hayir;
  degerGonder(0, d);
  bekle(17);
  ekranCiz("Test modu: renk değişti", "Sensörler takıldı, \"Sıfırla\"ya basıldı. Mankenin "
                                      "nefesi durduruldu: renk 23. saniyede kırmızı oldu.");
  bas("Kapat");

  // ATT geldi: QR.
  bas("Menü");
  bas("ATT: QR");
  ekranCiz("QR: hazırlanıyor", "Kol ünitesi metni çantadan istedi; parçalar geliyor.");
  qrGonder(-1, kOrnekOzet);
  ekranCiz("QR: olay özeti", "ATT telefonla okutur. Dakikada bir yenilenir; 5 dakika düğmeye "
                             "basılmazsa kapanır.");
  bas("Sonraki");
  qrGonder(0, kOrnekKazazede);
  ekranCiz("QR: kazazede", "\"Sonraki\" ile kullanımdaki her kazazede; sonuncudan sonra yine "
                           "olay özeti.");
}

}  // namespace

int main(int argc, char** argv) {
  const char* dosya = "ornekler/ekran_onizleme.html";
  if (argc > 1) dosya = argv[1];
  if (argc > 2) ekranEn = std::atoi(argv[2]);
  if (argc > 3) ekranBoy = std::atoi(argv[3]);
  if (ekranEn < 100 || ekranBoy < 100) {
    std::printf("Ekran en az 100 × 100 piksel olmalı.\n");
    return 1;
  }
  html = std::fopen(dosya, "w");
  if (html == nullptr) {
    std::printf("Dosya açılamadı: %s\n", dosya);
    return 1;
  }
  sayfaBasi();
  sayfalar();
  sayfaSonu(dosya);
  std::fclose(html);
  if (cakisan > 0) std::printf("Yazıları düğmelerin altında kalan ekran: %d\n", cakisan);
  if (dugmeYok) return 1;
  return 0;
}
