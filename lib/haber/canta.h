// Çanta ünitesi: kitin merkezi.
//
// Telsizden gelen mesajları kazazedelerin kaydına işler, personelin ziyaretini yürütür,
// kol ünitesine ve bilekliklere gidecek mesajları hazırlar. Donanımdan bağımsızdır:
// gelen her mesaj mesajAl() ile verilir, saniyede bir saniye() çağrılır; mesajları Wi-Fi ile
// göndermek merkezin programında (donanim/merkez). Bilgisayarda test edilir; simülatör de
// bütün mesajları bunun üzerinden gönderir.
//
// Kurallar:
//   - Bozuk mesaj, başka kitin mesajı ya da kitte olmayan kazazedenin mesajı yok sayılır.
//   - Bilekliğin düğmesine basılınca o kazazedenin ziyareti başlar. Başka bir kazazedenin
//     ziyareti sürüyorsa o ziyaret "atla" ile biter, o ana kadar bilinenler kayda yazılır
//     (proje kararı: personel kötüleşen kazazedeye gitmek için ziyareti yarıda bırakabilir).
//     Aynı kazazedenin ziyareti sürüyorsa düğme yok sayılır (iki kez gelen mesaj).
//   - Personelin girişi yalnız sürmekte olan ziyarete ve o ziyaretin şu anki ekranına
//     uyuyorsa işlenir.
//   - Her kazazedenin göz modülü kendi numarasını gönderir. Çanta ölçme zamanını seçer ve
//     modüle "ölç" der (GozIste): ziyaretin göz adımında 5 saniyede bir; ziyaret dışında göz
//     zamanı gelince, nefes ya da nabız durunca, renk kötüleşince 15 saniyede bir, sonuç
//     gelene kadar (sira.h, gozIstenmeli). Sonuç ziyaret sürüyorsa ziyarete, değilse
//     kazazedenin kaydına yazılır. İlk ziyareti bitmemiş kazazedede ziyaret dışında gelen
//     sonuç yok sayılır. Modül her sonucu üç kez gönderir (mesaj kaybolabilir): ziyaret
//     dışında 1 saniye içinde gelen tekrarlar aynı ölçüm sayılır.
//   - Sıradaki kazazede, sürmekte olan ziyaretin kazazedesi dışında sıradaki ilk
//     kazazededir (sira.h). Onun bilekliği yanıp söner; personel kazazedeyi kolay bulur.
//   - Kullanımdaki her bilekliğe saniyede bir durumu gider: renk, değerler, ziyaret sürüyor
//     mu. Bileklik bunları ekranında ve ışığında gösterir.
//   - QR metni kol ünitesi istediği an, o anki değerlerle hazırlanır. Kol ünitesi dakikada
//     bir isterse QR dakikada bir yenilenir (danışman: dinamik QR).
//   - Test modu (mankende deney): kol ünitesi bir kazazedeyi isteyince çanta onun anlık
//     değerlerini saniyede bir gönderir; kol ünitesi testi bitirince durur.
//   - Yeni olay: merkezin ekranından, "Emin misiniz?" sorusundan sonra istenir. Kit boşalır:
//     kazazedeler, ziyaret, sıra, QR ve test modu. Eski olayın kaydı önce arşive yazılır
//     (kayit.h, arsivAdiBul; donanim/merkez/main.cpp), silinmez.
//   - Yeniden açılış: kayıt yüklendikten sonraki ilk dakika sıraya sensör sorunu ve göz
//     zamanı girmez. Bileklikler Wi-Fi'ye yeniden bağlanır, değerler ve renkler yeniden
//     gelir; sonra mor olmayan herkesin gözü ölçülür (proje kararı, 11 Aralık 2026).

#pragma once

#include <cstdint>
#include <optional>

#include "kayit.h"
#include "mesaj.h"

// Yeniden açılışta beklenen süre.
constexpr int32_t kAcilisBeklemeMs = 60000;

// Sonuç gelmedikçe göz modülüne yeniden "ölç" deme aralığı (bir ölçüm yaklaşık 3 saniye).
constexpr int32_t kGozZiyaretTekrarMs = 5000;  // ziyaretin göz adımında
constexpr int32_t kGozTekrarMs = 15000;        // ziyaret dışında

class Canta {
 public:
  explicit Canta(int kitNo);

  // Telsizden gelen mesaj; simdiMs mesajın geldiği an. Döner: mesaj işlendi mi.
  bool mesajAl(const uint8_t m[], int uzunluk, uint32_t simdiMs);

  // Saniyede bir: kazazedelerin kaydını ve sürmekte olan ziyareti günceller.
  void saniye(uint32_t simdiMs);

  // Gönderilecek mesajlar. Döner: mesajın uzunluğu; gönderilecek mesaj yoksa 0.
  // m en az kMesajEnFazlaBayt yer almalı.
  int ekranMesajiHazirla(uint32_t simdiMs, uint8_t m[]) const;     // kol ünitesine, saniyede bir
  int yanipSonMesajiHazirla(uint32_t simdiMs, uint8_t m[]) const;  // sıradakinin bilekliğine
  int qrParcaAdedi() const;                                     // son istenen QR metni
  int qrParcaMesajiHazirla(int parca, uint8_t m[]) const;
  int degerMesajiHazirla(uint32_t simdiMs, uint8_t m[]) const;    // test modunda kol ünitesine
  // Bu kazazedenin bilekliğine, saniyede bir. Bileklik kullanımda değilse 0.
  int durumMesajiHazirla(int kazazede, uint32_t simdiMs, uint8_t m[]) const;

  // Bu kazazedenin göz modülüne "ölç"; saniyede bir çağrılır. Şimdi ölçülmeyecekse 0.
  int gozIsteMesajiHazirla(int kazazede, uint32_t simdiMs, uint8_t m[]);

  // Kalıcı bellek (kayit.h): çanta açılınca, ilk mesajdan önce bir kez yukle(), sonra
  // dakikada bir kaydet(). Döner: başarılı mı. Sürmekte olan ziyaret, test modu, QR ve
  // "bakılmamış kazazede var" bilgisi saklanmaz.
  bool kaydet(uint32_t simdiMs, const char* dosya) const {
    return kitKaydet(kit_, kKitBoyu, kitNo_, simdiMs, dosya);
  }
  bool yukle(uint32_t simdiMs, const char* dosya);

  // Yeni olay: kit boşalır. Önce kaydet() ile eski olay arşive yazılmalı.
  void yeniOlay();

  EkranBilgisi ekranBilgisi(uint32_t simdiMs) const;
  // Bir kazazedenin anlık değerleri: bilekliğe ve merkezin ekranına aynı değerler gider.
  Degerler degerler(int kazazede, uint32_t simdiMs) const;
  const Kazazede* kit() const { return kit_; }
  int kitNo() const { return kitNo_; }

 private:
  bool ziyaretSuruyor() const;
  bool siradaki(uint32_t simdiMs, SiraOgesi& o) const;
  bool sensorOkumasi(MesajTuru tur, int kazazede, const uint8_t m[], uint32_t simdiMs);
  bool dugme(int kazazede, uint32_t simdiMs);
  bool giris(int kazazede, const uint8_t m[], uint32_t simdiMs);
  bool goz(int kazazede, const uint8_t m[], uint32_t simdiMs);
  bool oyku(int kazazede, const uint8_t m[]);
  void qrHazirla(int kazazede, uint32_t simdiMs);

  int kitNo_;
  Kazazede kit_[kKitBoyu];
  bool gozIstendi_[kKitBoyu] = {};       // göz modülüne en az bir kez "ölç" denildi
  uint32_t gozIstekMs_[kKitBoyu] = {};   // en son ne zaman
  bool bakilmamisVar_ = false;  // personel bakılmamış kazazede olduğunu söyledi

  // Son ziyaret. std::optional: ya bir ziyaret var ya yok. Biten ziyaret yenisi başlayana
  // kadar kalır; kol ünitesi sonucunu gösterir.
  std::optional<Ziyaret> ziyaret_;
  int ziyaretKazazede_ = -1;

  // Son istenen QR metni.
  char qrYazi_[kQrEnFazlaBayt + 1] = {};
  int qrUzunluk_ = 0;
  int qrKazazede_ = -1;  // -1 = olay özeti
  int qrMetinNo_ = 0;    // her yeni metinde bir artar

  int testKazazede_ = -1;  // test modunda değerleri gönderilen kazazede; -1 = test yok

  // Yeniden açılış: kayıt yüklendi, ilk dakika henüz bitmedi.
  bool acilisBekleniyor_ = false;
  uint32_t yuklemeMs_ = 0;
};
