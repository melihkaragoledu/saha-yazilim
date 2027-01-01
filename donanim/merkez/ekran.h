// Merkezin ekranı (7" dokunmatik, yatay, 1024 × 600). SDL2 ile çizilir, yazılar SDL2_ttf ile.
//
// Sayfalar:
//   - Tablo: kitteki kazazedeler, her biri bir satır: bileklik ve renk, nabız ve
//     oksijen (normal dışı değer sarı, kritik değer kırmızı kutuda; gelmeyen değer
//     "ölçülemedi"); personelin gitmesi gerekiyorsa sebebi ("Nabzı durdu"), gerekmiyorsa
//     "Cihazlar izliyor"; son bakıştan beri geçen süre. Altında uyarı: hangi cihaz kontrol
//     edilmeli, nabız durduysa son ölçülen değer.
//     Solda renklere göre sayılar, sıradaki kazazede ("ÖNCELİKLİ KAZAZEDE": biri kötüleşti ya da
//     bakılmadı; "SIRADAKİ KONTROL": yalnız cihazına bakılacak; kimse yoksa "Başka kazazede var
//     mı?") ve "Olay özeti" (QR) düğmesi; sağ üstte "Yeni olay" düğmesi. Kutuya ya da bir satıra
//     dokununca o kazazede açılır: bakılması gerekiyorsa Bakış, gerekmiyorsa Kazazede sayfası.
//   - Bakış: personel kazazedenin yanında. Değerler ve cihazların durumu, yaş grubu (üç düğme),
//     olay (beş düğme, zorunlu değil), "Baktım". Yaş seçilmeden "Baktım" denemez. Bakarken
//     başka biri kırmızıya dönerse üstte "ÖNCE BURAYA GİT" yazar; seçilenler kayıtlıdır.
//     Tablo açıkken bilekliğin düğmesine basılınca da açılır: yanlış kişiye girilmesin.
//   - Kazazede: rengin sebebi; nabız ve oksijen birer satır: solda değer ve durumu
//     (normal, yüksek, düşük, kritik), sağda son 30 dakikanın grafiği (dakika kayıtlarından).
//     Altta Bakış düğmesi (yaş grubu, son bakış, nabzın durup durmadığı), "Bilgiler", "QR" ve "Yazdır".
//   - Bilgiler (lib/akis/bilgi.h): herkese bakıldıktan sonra tablonun solundaki mavi kutu
//     sıradaki kazazedeyi gösterir. "Konuşabiliyor mu?", sonra her sayfada bir soru, sonda
//     özet: "Düzelt", "Hepsini sil" (onay ister), "Kaydet". Sorarken çağrı çıkarsa üstte
//     turuncu yazar; girilenler kayıtlıdır, sonra kalınan yerden sürer.
//   - QR: ATT'nin telefonla okutacağı metin (lib/kayit: olay özeti ya da kazazedenin
//     metni). Dakikada bir yenilenir (danışman: dinamik QR).
//   - Fiş (fis.h): "Yazdır"a basınca kâğıdın önizlemesi açılır; fişin iki parçası yan yana
//     durur. Buradaki "Yazdır" yazıcıya gönderir, sonucu yazar (yazici.h).
//   - Yeni olay: "Emin misiniz?" Yanlışlıkla basılmasın diye "Evet" düğmesi "Yeni olay"
//     düğmesinden uzakta. Evet denince eski olay arşive yazılır, kit boşalır (main.cpp).
//     Altta "Eski olaylar", üstte "Çıkış" düğmesi.
//   - Çıkış: "Emin misiniz?" Evet denince kayıt yazılır, program kapanır, masaüstü gelir.
//     Tabloda değil burada: olay yerinde yanlışlıkla basılırsa takip durur.
//   - Eski olaylar: arşivdeki olaylar, en yeni önce; tarih yok (gerçek saat yok), numara var.
//     Birine dokununca o olayın tablosu, satıra dokununca o kazazedenin grafikleri açılır.
//     Yalnız bakılır: dosyalar ve süren olay değişmez. Değerler dakika kayıtlarındandır.
//   - Bakış ve Kazazede sayfasının üstünde "Bul": o kazazedenin bilekliği en çok 2 dakika beyaz
//     ile kendi rengi arasında yanıp söner (lib/haber/canta.h); yeniden basınca durur.
// Gizlilik: 5 dakika dokunulmazsa ekran tabloya döner.

#pragma once

#include <SDL.h>

#include <cstdint>

#include "canta.h"

constexpr int kMerkezEn = 1024;  // ekranın ölçüsü (piksel)
constexpr int kMerkezBoy = 600;

constexpr int32_t kKapanmaMs = 5 * 60000;  // bu kadar dokunulmazsa tabloya döner

// Deneme modunda tablonun üst bandındaki "DENEME · ÖRNEK VERİ" yazısının yeri.
constexpr int kDenemeX = 430;
constexpr int kDenemeEn = 400;

enum class MerkezSayfasi {
  Tablo, Bakis, Kazazede, Qr, Fis, BilgiKonusma, BilgiSoru, BilgiOzet, BilgiSil, YeniOlay, Cikis,
  EskiOlaylar, EskiTablo, EskiKazazede
};

struct EkranSecimi {
  MerkezSayfasi sayfa = MerkezSayfasi::Tablo;
  int kazazede = -1;       // Bakış, Kazazede ve QR sayfasının (eski olayda da) kazazedesi; QR'da -1 = olay özeti
  int soru = 0;            // BilgiSoru sayfasının sorusu (bilgi.h)
  bool duzelt = false;     // soru özetten açıldı: "Tamam" özete döner
  uint32_t dokunmaMs = 0;  // son dokunulan an
  bool dugmeyleAcildi = false;  // Bakış sayfası bilekliğin düğmesiyle açıldı
  int eskiYaprak = 0;        // Eski olaylar listesinin kaçıncı yaprağı; 0 = en yeniler
  int eskiNo = 0;            // bakılan eski olayın numarası
  bool yeniOlay = false;     // "Evet" denildi: main eski olayı arşive yazar, kiti boşaltır
  bool yazdir = false;       // "Yazdır" denildi: main fişi yazıcıya gönderir
  const char* yaziciSonucu = "";  // yazdırmanın sonucu; Fiş sayfasında yazar
  bool cikis = false;        // çıkış onaylandı: program kapanır
  bool arsivHatasi = false;  // arşiv yazılamadı: yeni olay başlamadı, sayfada yazılır
  bool deneme = false;       // deneme modu (deneme.cpp): ekranda ve QR'da örnek veri yazar
  bool attGeldi = false;     // deneme modu: örnek olay bitti, üst bantta yazar
};

// Yazı tiplerini açar (ör. DejaVuSans.ttf ve DejaVuSans-Bold.ttf). Döner: açıldı mı.
bool yaziTipleriniAc(const char* normal, const char* kalin);

void ekraniCiz(SDL_Renderer* cizici, const Canta& canta, EkranSecimi& secim, uint32_t simdiMs);

// Kazazedenin bilekliğinin düğmesine basıldı. Yalnız tablo açıkken işler.
void bilekligeBasildi(EkranSecimi& secim, int kazazede, uint32_t simdiMs);

// Ekrana dokunuldu (x, y: 1024 × 600 ekrandaki yer).
void dokunuldu(EkranSecimi& secim, Canta& canta, int x, int y, uint32_t simdiMs);
