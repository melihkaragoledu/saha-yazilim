// Merkezin ekranı (7" dokunmatik, yatay, 1024 × 600). SDL2 ile çizilir, yazılar SDL2_ttf ile.
//
// Sayfalar:
//   - Tablo: kitteki kazazedeler, her biri bir satır: bileklik ve renk, nabız ve
//     oksijen (normal dışı değer sarı, kritik değer kırmızı kutuda; gelmeyen değer
//     "ölçülemedi"); personelin gitmesi gerekiyorsa sebebi ("Nabzı durdu"), gerekmiyorsa
//     "Cihazlar izliyor"; son bakıştan beri geçen süre. Altında uyarı: hangi cihaz kontrol
//     edilmeli, nabız durduysa son ölçülen değer.
//     Solda renklere göre sayılar, sıradaki kazazede ("ÖNCELİKLİ KAZAZEDE": biri kötüleşti ya da
//     bakılmadı; "SIRADAKİ KONTROL": yalnız cihazına bakılacak), sürmekte olan ziyaret ve "Olay
//     özeti" (QR) düğmesi; sağ üstte "Yeni olay" düğmesi. Bir satıra dokununca o
//     kazazedenin sayfası açılır.
//   - Kazazede: rengin sebebi; nabız ve oksijen birer satır: solda değer ve durumu
//     (normal, yüksek, düşük, kritik), sağda son 30 dakikanın grafiği (dakika kayıtlarından).
//     Altta yaş grubu, son bakış, nabzın durup durmadığı, "Bilgiler" ve "ATT için QR".
//   - Bilgiler (lib/akis/bilgi.h): herkese bakıldıktan sonra tablonun solundaki mavi kutu
//     sıradaki kazazedeyi gösterir. "Konuşabiliyor mu?", sonra her sayfada bir soru, sonda
//     özet: "Düzelt", "Hepsini sil" (onay ister), "Kaydet". Sorarken çağrı çıkarsa üstte
//     turuncu yazar; girilenler kayıtlıdır, sonra kalınan yerden sürer.
//   - QR: ATT'nin telefonla okutacağı metin (lib/kayit: olay özeti ya da kazazedenin
//     metni). Dakikada bir yenilenir (danışman: dinamik QR).
//   - Yeni olay: "Emin misiniz?" Yanlışlıkla basılmasın diye "Evet" düğmesi "Yeni olay"
//     düğmesinden uzakta. Evet denince eski olay arşive yazılır, kit boşalır (main.cpp).
//     Altta "Eski olaylar", üstte "Çıkış" düğmesi.
//   - Çıkış: "Emin misiniz?" Evet denince kayıt yazılır, program kapanır, masaüstü gelir.
//     Tabloda değil burada: olay yerinde yanlışlıkla basılırsa takip durur.
//   - Eski olaylar: arşivdeki olaylar, en yeni önce; tarih yok (gerçek saat yok), numara var.
//     Birine dokununca o olayın tablosu, satıra dokununca o kazazedenin grafikleri açılır.
//     Yalnız bakılır: dosyalar ve süren olay değişmez. Değerler dakika kayıtlarındandır.
// Gizlilik: 5 dakika dokunulmazsa ekran tabloya döner (personel bilekliğindeki QR de 5
// dakikada kapanır).

#pragma once

#include <SDL.h>

#include <cstdint>

#include "canta.h"

constexpr int kMerkezEn = 1024;  // ekranın ölçüsü (piksel)
constexpr int kMerkezBoy = 600;

// Deneme modunda tablonun üst bandındaki "DENEME · ÖRNEK VERİ" yazısının yeri.
constexpr int kDenemeX = 430;
constexpr int kDenemeEn = 400;

enum class MerkezSayfasi {
  Tablo, Kazazede, Qr, BilgiKonusma, BilgiSoru, BilgiOzet, BilgiSil, YeniOlay, Cikis,
  EskiOlaylar, EskiTablo, EskiKazazede
};

struct EkranSecimi {
  MerkezSayfasi sayfa = MerkezSayfasi::Tablo;
  int kazazede = -1;       // Kazazede ve QR sayfasının (eski olayda da) kazazedesi; QR'da -1 = olay özeti
  int soru = 0;            // BilgiSoru sayfasının sorusu (bilgi.h)
  bool duzelt = false;     // soru özetten açıldı: "Tamam" özete döner
  uint32_t dokunmaMs = 0;  // son dokunulan an
  int eskiYaprak = 0;        // Eski olaylar listesinin kaçıncı yaprağı; 0 = en yeniler
  int eskiNo = 0;            // bakılan eski olayın numarası
  bool yeniOlay = false;     // "Evet" denildi: main eski olayı arşive yazar, kiti boşaltır
  bool cikis = false;        // çıkış onaylandı: program kapanır
  bool arsivHatasi = false;  // arşiv yazılamadı: yeni olay başlamadı, sayfada yazılır
  bool deneme = false;       // deneme modu (deneme.cpp): ekranda ve QR'da örnek veri yazar
  bool attGeldi = false;     // deneme modu: örnek olay bitti, üst bantta yazar
};

// Yazı tiplerini açar (ör. DejaVuSans.ttf ve DejaVuSans-Bold.ttf). Döner: açıldı mı.
bool yaziTipleriniAc(const char* normal, const char* kalin);

void ekraniCiz(SDL_Renderer* cizici, const Canta& canta, EkranSecimi& secim, uint32_t simdiMs);

// Ekrana dokunuldu (x, y: 1024 × 600 ekrandaki yer).
void dokunuldu(EkranSecimi& secim, Canta& canta, int x, int y, uint32_t simdiMs);
