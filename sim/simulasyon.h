// Simülasyon: sanal kazazedeler, bir kit ve bir sanal personel, saniye saniye.
//
// Kit gerçekteki gibi mesajlarla konuşur (mesaj.h): sensörler, bilekliğin düğmesi ve kol
// ünitesi (kol.h) çanta ünitesine (canta.h) mesaj gönderir; çanta kol ünitesine ekran
// bilgisini ve QR parçalarını gönderir. Personel kol ünitesinin ekranını okur, düğmelerine
// basar. Böylece haberleşme ve kol ünitesinin sayfaları da denenir.
//
// Her saniye sırasıyla:
//   1. Sahnedeki kazazedelerin sensörleri okuma mesajı gönderir (sanal.h).
//   2. Çanta ünitesi kitteki her kazazedeyi ve sürmekte olan ziyareti günceller, kol
//      ünitesine ekran bilgisini gönderir.
//      Göz ölçme zamanı gelen kazazedenin göz modülüne "ölç" der; modül 3 saniye sonra
//      sonucu gönderir. Gözü kapalıysa ölçemez (gozKapali).
//   3. Sanal personel çalışır: kol ünitesinin gösterdiği sıradaki kazazedeye yürür,
//      bilekliğin düğmesine basıp ziyareti başlatır. Kol ünitesinin ekranına göre yaş
//      grubunu seçer, sensörleri ve gözlüğü takar; göz kapalıysa kapağını elle açar; yeni
//      kazazedenin öyküsünü işaretler. Yerinden çıkmış sensörü görürse yerine takar.
//   4. Renk değişimleri günlüğe yazılır.
// ATT gelince simülasyon biter; kayıt ve QR metinleri o anki kitten alınır.
//
// Ziyaret sürerken ya da yürürken kol ünitesi başka bir kazazedenin kırmızıya döndüğünü
// söylerse personel ziyareti bırakıp (bilinenler kayda yazılır) ya da yolunu değiştirip ona
// gider (uyarideGit; kapalıysa önce elindeki işi bitirir). Sahnede bileklik alamayan
// kazazede kalırsa (kitte 10 bileklik var) personel ona gitmez.

#pragma once

#include <cstdint>
#include <vector>

#include "canta.h"
#include "kol.h"
#include "sanal.h"

constexpr int kSahneEnFazla = 16;

struct SimAyarlari {
  int kitNo = 7;
  uint32_t attMs = 30 * 60000u;          // ATT'nin geldiği an
  int32_t yurumeMs = 15000;              // iki kazazede arası yürüme
  int32_t cevapMs = 4000;                // bir düğmeye basma, yaş grubunu seçme
  int32_t gozOlcmeMs = 10000;            // kapalı göz kapağını elle açıp ölçtürme
  int32_t modulMs = 3000;                // göz modülünün bir ölçümü
  int32_t sensorTakmaMs = 20000;         // bileklik ve solunum sensörünü takma
  int32_t duzeltmeMs = 10000;            // çıkan sensörü yerine takma
  int32_t enUzunBeklemeMs = 2 * 60000;   // "ölçülüyor" ekranında en çok bu kadar beklenir
  bool uyarideGit = true;                // kırmızı uyarısında ziyareti bırakıp gider
  uint32_t tohum = 1;                    // rastgele sayılar: aynı tohum, aynı simülasyon
};

enum class OlayTuru {
  YolaCikti,         // personel sıradaki kazazedeye yürüyor
  SensorDuzeltildi,  // personel yerinden çıkan sensörü taktı
  ZiyaretBasladi,
  ZiyaretBitti,
  Atlandi,           // ölçüm gelmedi, personel ziyareti bitirdi
  Birakildi,         // başka kazazede kırmızıya döndü, personel ziyareti bıraktı
  RenkDegisti,
  AttGeldi
};

struct Olay {
  uint32_t zamanMs = 0;
  OlayTuru tur = OlayTuru::AttGeldi;
  int bileklik = -1;            // 0 = H01
  int sahne = -1;               // senaryodaki kazazede
  Sebep sebep = Sebep::Goz;     // YolaCikti
  Renk renk = Renk::Belirsiz;   // ZiyaretBitti, Atlandi, RenkDegisti: yeni renk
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
  const Canta& canta() const { return canta_; }  // merkezin deneme modu ekrana bunu çizer
  int sahneAdedi() const { return adet_; }
  const SanalKazazede& sahne(int i) const { return sahne_[i]; }
  int bileklikOf(int sahne) const { return bileklik_[sahne]; }  // -1 = bileklik takılmadı
  int sahneOf(int bileklik) const;                               // -1 = bileklik boşta

  const KolUnitesi& kol() const { return kol_; }

  // ATT geldi: personel kol ünitesinde QR sayfasını açar, kazazedenin QR'ına gelene kadar
  // "Sonraki"ye basar. Kol ünitesi metni çantadan ister (QrIste); çanta parça parça
  // gönderir (QrParca). kazazede -1 = olay özeti. Döner: metnin uzunluğu; metin gelmezse
  // ya da yer yetmezse -1.
  int qrMetni(int kazazede, char* yazi, int boyut);

  const std::vector<Olay>& olaylar() const { return olaylar_; }
  // Günlük satırı, ör. "12:35  H03 (iç kanama)  ziyaret bitti: SARI".
  void olayYaz(const Olay& o, char* yazi, int boyut) const;

 private:
  enum class Is { Bos, Yolda, Duzeltiyor, Ziyarette };

  void gozModulleri(uint32_t t);
  void personel(uint32_t t);
  void ziyaretBaslat(uint32_t t, bool yeni);
  void ziyaretiBitir(uint32_t t, OlayTuru tur);
  bool uyariyaBak(uint32_t t);
  void oykuIsaretle(uint32_t t);
  bool bakilmamisVar() const;
  void olay(OlayTuru tur, uint32_t t, int bileklik, int sahne, Sebep sebep = Sebep::Goz,
            Renk renk = Renk::Belirsiz, Renk onceki = Renk::Belirsiz);

  // Çanta ile kol ünitesi arasındaki telsiz: mesajlar hemen ve kaybolmadan gider.
  void kolaEkranGonder(uint32_t t);
  void cantayaGonder(const uint8_t m[], int n, uint32_t t);
  bool bas(const char* dugme, uint32_t t);  // personel kol ünitesinde bu düğmeye basar

  SimAyarlari ayar_;
  SanalKazazede sahne_[kSahneEnFazla];
  SanalSensorler sensor_[kSahneEnFazla];
  bool gozOlcuyor_[kSahneEnFazla] = {};       // göz modülü ölçüyor
  uint32_t gozBitisMs_[kSahneEnFazla] = {};   // ölçümün biteceği an
  int bileklik_[kSahneEnFazla];  // sahnedeki kazazedenin bilekliği
  int adet_;
  Canta canta_;
  KolUnitesi kol_;
  Rastgele rastgele_;
  uint32_t simdi_ = 0;
  bool bitti_ = false;

  Is is_ = Is::Bos;
  uint32_t isBitisMs_ = 0;
  int hedefBileklik_ = -1;
  int hedefSahne_ = -1;
  Ekran sonEkran_ = Ekran::Bitti;
  uint32_t ekranBasMs_ = 0;

  bool renkBiliniyor_[kKitBoyu] = {};
  Renk sonRenk_[kKitBoyu] = {};
  std::vector<Olay> olaylar_;
};
