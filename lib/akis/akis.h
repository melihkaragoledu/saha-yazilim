// Ölçüm akışı: personelin bir kazazedeye yaptığı ziyaret, adım adım.
//
// Kol ünitesi ekranı her adımda tek bir soru gösterir; personel tek dokunuşla
// cevaplar. Bu dosya hangi ekranın gösterileceğine karar verir ve sonuçları
// kazazedenin kaydına yazar. Ekran çizmez, sensör okumaz: cevapları ve kazazedenin
// sensörlerini alır. Bu yüzden bilgisayarda test edilir.
//
// Her kazazedenin kendi bilekliği ve solunum sensörü var (danışman kararı, 6 Aralık
// 2026). İkisi ilk ziyarette takılır ve ATT gelene kadar sürekli ölçer. Ziyarette
// personel yalnız sensörle ölçülemeyeni girer: yaş grubu ve bilinç. Göz maskesi de
// takılır; göz hareketi ve sıcaklık rengi etkilemez, kayda girer (maske.h).
//
// Bir ziyaretin ekranları, sırasıyla:
//   1. Tür: yetişkin / çocuk / bebek. Sadece ilk ziyarette sorulur.
//   2. Sensörleri tak: bileklik ve solunum sensörü. İkisinden de okuma gelince ekran
//      kendiliğinden geçer; sensörler zaten okuma gönderiyorsa hiç gösterilmez.
//   3. Bilinç soruları: komuta uyuyor mu (yetişkin) ya da AVPU (çocuk ve bebek;
//      göz → ses → ağrı, her biri evet/hayır).
//   4. Maskeyi tak: göz maskesi. Gözleri kapattığı için bilinç sorularından sonra
//      takılır. Maskeden okuma gelince ekran kendiliğinden geçer. Personel "maske yok"
//      derse bu kazazedeye bir daha sorulmaz. Maske zaten takılıysa gösterilmez.
//   5. Ölçülüyor: sorular bitti, renk için sensör değeri bekleniyor.
//   6. Bitti: sonuç kazazedenin kaydına yazıldı.
//
// Sorular cevaplanınca renk belli ise ziyaret biter. Sensörler sürekli ölçtüğü için
// tekrar ziyarette de yeni bir sayım beklenmez. Örnek: nefes alıyor, nabzı anormal,
// bilinci açık: sarı. İlk ziyarette sensör "nefes yok" derse ziyaret soruları
// beklemeden biter (kırmızı; START: "etiketle ve geç"). Tekrar ziyarette kırmızı
// kazazedeye de bilinç soruları sorulur; cevaplar ATT için kayda girer.
//
// Ziyaret sürerken renk yalnız sensörlerin o anki değerleriyle ve bu ziyaretin
// cevaplarıyla verilir, önceki ziyaretin değerleriyle verilmez. Sensör o an emin
// değilse ya da yerinde değilse ziyaret bekler.
//
// Personel "atla" derse ziyaret o an biter; o ana kadar bilinenler kayda yazılır.

#pragma once

#include <cstdint>

#include "bileklik.h"
#include "kanul.h"
#include "maske.h"
#include "triyaj.h"

// Değerler ATT gelene kadar 1 dakikalık pencerelerle kaydedilir (danışman).
constexpr int32_t kDakikaMs = 60000;

// Kazazedenin bir dakikalık kaydı.
struct DakikaKaydi {
  uint32_t bitisMs = 0;        // dakikanın bittiği an
  int16_t nefes = -1;          // bu dakikada biten solunum dakikasının nefes sayısı; -1 = yok
  int16_t nabiz = -1;          // dakikanın ortalama nabzı; -1 = bilinmiyor
  int16_t spo2 = -1;           // dakikanın ortalama oksijeni; -1 = bilinmiyor
  bool nefesYok = false;       // dakikanın bir anında "nefes yok" vardı
  bool nabizYok = false;       // dakikanın bir anında "nabız yok" vardı
  int16_t gozOlcum = 0;        // dakikada biten göz ölçümü; 0 = ölçülmedi
  int16_t gozHareket = 0;      // bunlardan hareket görülenler
  int16_t sicaklik = -1;       // dakikanın ortalama maske sıcaklığı, onda bir °C; -1 = yok
  Renk renk = Renk::Belirsiz;  // dakikanın sonundaki renk
};

// Son kKapasite dakikanın kayıtları. Yer dolunca en eski kayıt silinir. ATT bu kayıtları
// QR'dan görür: son değerler, geçmiş dakikalar ve dakikalara göre grafik (danışman).
class Gecmis {
 public:
  static constexpr int kKapasite = 120;  // son 2 saat (proje kararı, 6 Aralık 2026)

  void ekle(const DakikaKaydi& d);
  int adet() const { return adet_; }      // tutulan kayıt
  int toplam() const { return toplam_; }  // eklenen bütün kayıtlar, silinenler dahil

  // i. kayıt: 0 tutulanların en eskisi, adet() - 1 en yenisi.
  const DakikaKaydi& kayit(int i) const;

 private:
  DakikaKaydi kayitlar_[kKapasite];
  int yaz_ = 0;   // sıradaki kaydın yazılacağı yer
  int adet_ = 0;
  int toplam_ = 0;
};

// Sürmekte olan dakikanın toplamları; kazazedeGuncelle doldurur.
struct DakikaToplami {
  bool basladi = false;     // sensörlerden ilk okuma geldi, dakikalar sayılıyor
  uint32_t basMs = 0;       // sürmekte olan dakikanın başı
  int solunumDakikasi = 0;  // solunum sensörünün kayda geçen son dakikası (dakikaSayisi)
  long nabizToplam = 0;
  int nabizAdet = 0;
  long spo2Toplam = 0;
  int spo2Adet = 0;
  bool nabizYok = false;
  bool nefesYok = false;
  int gozOlcum = 0;
  int gozHareket = 0;
  int gozOlcumGorulen = 0;    // maskenin olcumSayisi(), son çağrıda
  int gozHareketGorulen = 0;  // maskenin hareketSayisi(), son çağrıda
  long sicaklikToplam = 0;
  int sicaklikAdet = 0;
};

// Renk titremesi önlemi. Değer normal sınıra çok yakınsa sensörün küçük oynaması rengi
// saniyeler içinde gidip getirir (simülatörde nabzı tam 100 olan kazazedede 30 dakikada 124
// değişim). Ziyaretten sonra sensörlerle değişen renk ve kritik değer uyarısı ancak
// kRenkBeklemeMs boyunca farklı kalırsa kabul edilir. "Nefes yok" ve "nabız yok"
// beklemez. Personelin ziyarette girdiği bilinç cevabı da beklemez. Süre proje kararı;
// danışman değiştirebilir.
constexpr int32_t kRenkBeklemeMs = 30000;

// kazazedeGuncelle doldurur; kazazedeKarari kullanır.
struct RenkFiltresi {
  bool var = false;        // kabul edilmiş bir karar var
  Karar kabul{};           // kabul edilen karar
  bool farkli = false;     // anlık karar kabul edilenden farklı
  uint32_t farkBasMs = 0;  // ne zamandan beri farklı
};

// Bir kazazedenin çanta ünitesindeki kaydı ve sensörleri.
struct Kazazede {
  bool turSecildi = false;  // yaş grubu (bulgular.yas) seçildi mi?
  // Bilinen son bulgular: bilinç son ziyaretten, nabız ve solunum sensörlerden.
  Bulgular bulgular;
  bool nefesYokGoruldu = false;  // bir kez "nefes yok" görüldü: kırmızı kalır
  bool olculdu = false;          // en az bir ziyaret bitti
  uint32_t sonZiyaretMs = 0;     // son ziyaretin bittiği zaman
  // Son ziyaret bittiğindeki renk ve kritik değer uyarısı: sıra, kötüleşmeyi buna göre anlar.
  Renk ziyaretRengi = Renk::Belirsiz;
  Adim ziyaretUyarisi = Adim::Hicbiri;
  Bileklik bileklik;             // nabız ve oksijen
  Kanul solunum;                 // solunum sensörü
  Maske maske;                   // göz maskesi: göz hareketi ve sıcaklık
  bool maskeYok = false;         // personel "maske yok" dedi: maske bir daha sorulmaz
  uint8_t oyku = 0;              // olay öyküsü: öykü değerlerinin toplamı; rengi etkilemez, kayda girer
  Gecmis gecmis;                 // dakika kayıtları
  DakikaToplami dakika;          // sürmekte olan dakika
  RenkFiltresi renkFiltresi;     // renk titremesi önlemi
};

// Olay öyküsü: personelin gördüğü ya da duyduğu, ATT'nin bilmesi gereken olay. Rengi
// etkilemez (danışman: renk olaya değil üç değere bakar); kayda ve QR'a girer. Personel
// kol ünitesinden istediği an işaretler ya da kaldırır (ekranı 9. adımda). Liste öneri;
// danışman değiştirebilir.
enum class Oyku : uint8_t { Dusme, KafaCarpmasi, Bayilma, Enkaz, Yanik };
constexpr int kOykuSayisi = 5;

// Kayıtta öyküler tek bir sayıda tutulur: her öykünün bir değeri var (1, 2, 4, 8, 16), sayı
// işaretli öykülerin değerlerinin toplamı. Ör. 9 = 1 + 8: düşme ve enkaz altında kalma.
constexpr int kOykuDegeri[kOykuSayisi] = {1, 2, 4, 8, 16};
constexpr int kOykuEnFazla = 31;  // hepsi işaretli: 1 + 2 + 4 + 8 + 16

inline bool oykuVar(const Kazazede& k, Oyku o) {
  const int d = kOykuDegeri[static_cast<int>(o)];
  return (k.oyku / d) % 2 == 1;
}

inline void oykuYaz(Kazazede& k, Oyku o, bool var) {
  const int d = kOykuDegeri[static_cast<int>(o)];
  if (var && !oykuVar(k, o)) k.oyku = k.oyku + d;
  if (!var && oykuVar(k, o)) k.oyku = k.oyku - d;
}

// Çanta ünitesi her kazazede için saniyede bir çağırır:
//   - Sensörlerin bilinen değerlerini kazazedenin kaydına yazar; sensör o an emin
//     değilse kayıttaki değer kalır.
//   - Her dakikanın sonunda dakika kaydını ekler. Dakikalar sensörlerden ilk okuma
//     gelince başlar. Nabız ve oksijen dakikanın ortalamasıdır (saniyede bir alınan
//     değerlerin). Nefes, solunum sensörünün bu dakikada biten dakikasından gelir;
//     iki saat farklı başladığı için bir dakikaya kadar geriden gelebilir. Göz
//     ölçümleri dakikada biten ölçümlerdir; maske sıcaklığı dakikanın ortalamasıdır.
//   - Çağrılar bir süre kesilirse aradaki dakikalar boş kayıtla girer.
//   - Renk titremesi önlemini işletir (RenkFiltresi).
void kazazedeGuncelle(Kazazede& k, uint32_t simdiMs);

// Kazazedenin şu anki rengi: kayıttaki bulgular, sensörlerin bilinen değerleriyle.
// İlk ziyaret bittikten sonra sensörle gelen değişim kRenkBeklemeMs sürünce görünür;
// o zamana kadar kabul edilen karar döner. "Nefes yok" ve "nabız yok" hemen görünür.
Karar kazazedeKarari(const Kazazede& k, uint32_t simdiMs);

enum class Ekran {
  Tur,        // yetişkin / çocuk / bebek
  SensorTak,  // bilekliği ve solunum sensörünü tak
  Komuta,     // komuta uyuyor mu? (yetişkin)
  AvpuGoz,    // gözleri açık, uyanık mı? (çocuk, bebek)
  AvpuSes,    // sese tepki veriyor mu?
  AvpuAgri,   // ağrıya uygun tepki veriyor mu? (ör. eli itiyor)
  MaskeTak,   // göz maskesini tak (bilinç sorularından sonra)
  Olcuyor,    // soru kalmadı; sensör değeri bekleniyor
  Bitti
};

class Ziyaret {
 public:
  // Ziyaret başlar: personel kazazedenin bilekliğinin düğmesine bastı.
  Ziyaret(Kazazede& k, uint32_t simdiMs);

  // Personelin girişleri. Gösterilen ekrana uymayan giriş yok sayılır.
  void tur(Yas y, uint32_t simdiMs);        // Tur ekranında
  void cevap(bool evet, uint32_t simdiMs);  // evet/hayır soran ekranlarda
  void maskeYok(uint32_t simdiMs);          // MaskeTak ekranında: bu kazazedeye maske yok
  void atla(uint32_t simdiMs);              // her ekranda: ziyareti bitir

  // Sensörlerden gelen yeni okumalar için düzenli çağrılır (ör. saniyede bir).
  void guncelle(uint32_t simdiMs);

  Ekran ekran() const { return ekran_; }
  bool tekrar() const { return !ilk_; }  // tekrar ziyaret mi?

  // Ziyaret sürerken bu ziyaretteki bulgularla karar; bitince kazazedeKarari.
  Karar karar(uint32_t simdiMs) const;

 private:
  Bulgular anlik(uint32_t simdiMs) const;
  bool sensorlerTakildi(uint32_t simdiMs) const;
  void ilerle(uint32_t simdiMs);
  void bitir(uint32_t simdiMs);

  Kazazede& k_;
  bool ilk_;
  bool turSecildi_;
  Bulgular yeni_;  // bu ziyarette personelin girdikleri: yaş grubu ve bilinç
  bool maskeYok_ = false;  // bu ziyarette "maske yok" dendi
  Ekran ekran_ = Ekran::Tur;
  Ekran avpuAdim_ = Ekran::AvpuGoz;  // AVPU zincirinde sıradaki soru
};
