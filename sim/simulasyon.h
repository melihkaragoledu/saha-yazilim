// Simülasyon: sanal kazazedeler, bir kit ve bir sanal personel, saniye saniye.
//
// Kit gerçekteki gibi çalışır: sensörler merkeze (canta.h) mesaj gönderir (mesaj.h); sanal
// personel tablette ne yazdığına bakar (EkranBilgisi) ve dokunur (yasSec, bakildi...).
//
// Her saniye sırasıyla:
//   1. Sahnedeki kazazedelerin sensörleri okuma mesajı gönderir (sanal.h).
//   2. Merkez kitteki her kazazedeyi günceller.
//   3. Sanal personel çalışır: tabletin gösterdiği sıradaki kazazedeye yürür. İlk bakışta
//      yaş grubunu seçer, olayı işaretler, cihazları takar. Yerinden çıkmış cihazı yerine
//      takar. Değerler gelince "Baktım"a basar. Bileklik takılmamış kazazede varsa önce ona
//      gider; yalnız kötüleşen ya da ilk bakışı yarıda kalan biri varsa o önce gelir.
//   4. Renk değişimleri günlüğe yazılır.
// ATT gelince simülasyon biter; kayıt ve QR metinleri o anki kitten alınır.
//
// Bakarken ya da yürürken tablet başka bir kazazedenin kırmızıya döndüğünü yazarsa personel
// bırakıp ona gider (uyarideGit; kapalıysa önce elindeki işi bitirir). Yarıda kalan ilk bakış
// sırada kalır, sonra tamamlanır. Sahnede bileklik alamayan kazazede kalırsa (kitte 10
// bileklik var) personel ona gitmez.

#pragma once

#include <cstdint>
#include <vector>

#include "canta.h"
#include "sanal.h"

constexpr int kSahneEnFazla = 16;

struct SimAyarlari {
  int kitNo = 7;
  uint32_t attMs = 30 * 60000u;          // ATT'nin geldiği an
  int32_t yurumeMs = 15000;              // iki kazazede arası yürüme
  int32_t cevapMs = 4000;                // bir düğmeye basma, yaş grubunu seçme
  int32_t sensorTakmaMs = 20000;         // bilek ve parmak cihazını takma
  int32_t duzeltmeMs = 10000;            // çıkan sensörü yerine takma
  int32_t enUzunBeklemeMs = 2 * 60000;   // hiç değer gelmezse en çok bu kadar beklenir
  int32_t tekDegerMs = 30000;            // bir değer geldi, öteki gelmedi: bu kadar beklenir
  int32_t tekrarBakisMs = 10000;         // tekrar bakış en az bu kadar sürer
  bool uyarideGit = true;                // kırmızı uyarısında bırakıp gider
  uint32_t tohum = 1;                    // rastgele sayılar: aynı tohum, aynı simülasyon
};

enum class OlayTuru {
  YolaCikti,         // personel sıradaki kazazedeye yürüyor
  SensorDuzeltildi,  // personel yerinden çıkan sensörü taktı
  BakisBasladi,
  BakisBitti,        // personel "Baktım"a bastı
  Atlandi,           // ölçüm gelmedi, personel yine de "Baktım"a bastı
  Birakildi,         // başka kazazede kırmızıya döndü, personel "Baktım"a basmadan gitti
  RenkDegisti,
  AttGeldi
};

struct Olay {
  uint32_t zamanMs = 0;
  OlayTuru tur = OlayTuru::AttGeldi;
  int bileklik = -1;            // 0 = H01
  int sahne = -1;               // senaryodaki kazazede
  Sebep sebep = Sebep::Sensor;  // YolaCikti
  bool yeni = false;            // YolaCikti: bileklik takılmamış kazazedeye
  Renk renk = Renk::Belirsiz;   // BakisBitti, Atlandi, RenkDegisti: yeni renk
  Renk onceki = Renk::Belirsiz; // RenkDegisti
};

class Simulasyon {
 public:
  Simulasyon(const SanalKazazede sahne[], int adet, const SimAyarlari& ayar = SimAyarlari{});

  void saniye();     // 1 saniye ilerler
  void calistir();   // ATT gelene kadar

  uint32_t simdi() const { return simdi_; }
  bool bitti() const { return bitti_; }
  const SimAyarlari& ayar() const { return ayar_; }
  const Kazazede* kit() const { return canta_.kit(); }
  Canta& canta() { return canta_; }  // deneme modunda ekrandan bilgi girilir
  const Canta& canta() const { return canta_; }  // merkezin deneme modu ekrana bunu çizer
  int sahneAdedi() const { return adet_; }
  const SanalKazazede& sahne(int i) const { return sahne_[i]; }
  int bileklikOf(int sahne) const { return bileklik_[sahne]; }  // -1 = bileklik takılmadı
  int bakilan() const { return is_ == Is::Bakiyor ? hedefBileklik_ : -1; }  // personel başında
  int sahneOf(int bileklik) const;                               // -1 = bileklik boşta

  const std::vector<Olay>& olaylar() const { return olaylar_; }
  // Günlük satırı, ör. "12:35  H03 (iç kanama)  bakış bitti, SARI".
  void olayYaz(const Olay& o, char* yazi, int boyut) const;

 private:
  enum class Is { Bos, Yolda, Duzeltiyor, Bakiyor };

  void personel(uint32_t t);
  void yolaCik(uint32_t t);
  void bakisBaslat(uint32_t t);
  void bakisSaniyesi(uint32_t t);
  void bakisiBitir(uint32_t t, OlayTuru tur);
  bool acilCagri(uint32_t t) const;
  int bakilmamis() const;   // bileklik takılmamış ilk kazazede; -1 = yok
  int bosBileklik(uint32_t t) const;  // -1 = yok
  void olay(OlayTuru tur, uint32_t t, int bileklik, int sahne, Sebep sebep = Sebep::Sensor,
            Renk renk = Renk::Belirsiz, Renk onceki = Renk::Belirsiz);

  SimAyarlari ayar_;
  SanalKazazede sahne_[kSahneEnFazla];
  SanalSensorler sensor_[kSahneEnFazla];
  int bileklik_[kSahneEnFazla];  // sahnedeki kazazedenin bilekliği
  int adet_;
  Canta canta_;
  Rastgele rastgele_;
  uint32_t simdi_ = 0;
  bool bitti_ = false;

  Is is_ = Is::Bos;
  uint32_t isBitisMs_ = 0;
  int hedefBileklik_ = -1;
  int hedefSahne_ = -1;
  uint32_t bakisBasMs_ = 0;   // bakış ne zaman başladı
  uint32_t yasMs_ = 0;        // yaş grubu ne zaman seçildi
  bool tekDeger_ = false;     // yalnız bir değer geldi, öteki bekleniyor
  uint32_t tekDegerMs_ = 0;   // ne zamandan beri

  bool renkBiliniyor_[kKitBoyu] = {};
  Renk sonRenk_[kKitBoyu] = {};
  std::vector<Olay> olaylar_;
};
