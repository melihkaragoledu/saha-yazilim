// Ölçüm akışı: personelin bir kazazedeye yaptığı ziyaret, adım adım.
//
// Kol ünitesi ekranı her adımda tek bir iş gösterir; personel tek dokunuşla
// cevaplar. Bu dosya hangi ekranın gösterileceğine karar verir ve sonuçları
// kazazedenin kaydına yazar. Ekran çizmez, sensör okumaz: personelin girişlerini ve
// kazazedenin sensörlerini alır. Bu yüzden bilgisayarda test edilir.
//
// Her kazazedenin iki cihazı var: bilekte bileklik (nabız), parmakta parmak cihazı (oksijen).
// İkisi ilk ziyarette takılır ve ATT gelene kadar sürekli ölçer. Personel ölçüm yapmaz.
//
// Bir ziyaretin ekranları, sırasıyla:
//   1. Tür: yetişkin / çocuk / bebek. Sadece ilk ziyarette sorulur. Yanlış seçildiyse
//      personel sonraki ekranlardan birinde (ya da sonraki bir ziyarette) yeniden sordurur;
//      seçince ziyaret kaldığı yerden sürer.
//   2. Cihazları tak. İkisinden de okuma gelince ekran kendiliğinden geçer; cihazlar zaten
//      okuma gönderiyorsa hiç gösterilmez.
//   3. Ölçülüyor: renk için değer bekleniyor. Personel cihazlara bakar.
//   4. Bitti: sonuç kazazedenin kaydına yazıldı.
//
// Renk belli olunca ziyaret biter. İlk ziyarette renk kırmızı çıkarsa öteki değer
// beklenmez (START: "etiketle ve geç"). Bir değer gelir, öteki kTekDegerMs içinde gelmezse
// (ör. parmak yaralı, cihaz takılamıyor) o değer "ölçülemedi" sayılır, ziyaret biter. Tekrar
// ziyaret en az kTekrarEnAzMs sürer: personel bu sırada cihazlara bakar.
//
// Personel "atla" derse ziyaret o an biter; o ana kadar bilinenler kayda yazılır.

#pragma once

#include <cstdint>

#include "bileklik.h"
#include "bilgi.h"
#include "triyaj.h"

// Değerler ATT gelene kadar 1 dakikalık pencerelerle kaydedilir (danışman).
constexpr int32_t kDakikaMs = 60000;

// Tekrar ziyaretin en kısa süresi (proje kararı).
constexpr int32_t kTekrarEnAzMs = 10000;

// Ziyarette bir değer geldikten sonra öteki bu kadar beklenir (proje kararı).
constexpr int32_t kTekDegerMs = 30000;

// Nabız bu kadar süre kesintisiz yoksa renk mor olur (süreyi doktor söyledi, Aralık 2026).
constexpr int32_t kMorMs = 15 * 60000;

// Renk hemen değişir. Değer tam sınırda oynarken personel durmadan çağrılmasın diye: kırmızı
// görülen kazazede ancak bu kadar süre kırmızı kalmazsa "düzeldi" sayılır (proje kararı).
constexpr int32_t kDuzelmeMs = 2 * 60000;

// Aynı sebeple: personel gelene kadar renk düzeldiyse ziyarete son bir dakikanın en kötü
// rengi yazılır (proje kararı).
constexpr int32_t kKotuRenkMs = 60000;

// Kazazedenin bir dakikalık kaydı.
struct DakikaKaydi {
  uint32_t bitisMs = 0;        // dakikanın bittiği an
  int16_t nabiz = -1;          // dakikanın ortalama nabzı; -1 = bilinmiyor
  int16_t spo2 = -1;           // dakikanın ortalama oksijeni; -1 = bilinmiyor
  bool nabizYok = false;       // dakikanın bir anında "nabız yok" vardı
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
  bool basladi = false;  // cihazlardan ilk okuma geldi, dakikalar sayılıyor
  uint32_t basMs = 0;    // sürmekte olan dakikanın başı
  long nabizToplam = 0;
  int nabizAdet = 0;
  long spo2Toplam = 0;
  int spo2Adet = 0;
  bool nabizYok = false;
};

// Bir değerin gelmesi nasıl kesildi? Personele ipucu: cihaz çıkarılınca değer aniden kesilir,
// durum kötüleşirken önce azalır. Kesin değildir, rengi etkilemez: nabız aniden de durabilir.
enum class Kesilme { Yok, Aniden, Azalarak };

// Bir değerin (nabız ya da oksijen) izi; kazazedeGuncelle doldurur.
struct DegerIzi {
  int son = -1;  // bilinen son değer; -1 = hiç ölçülmedi
  Kesilme kesilme = Kesilme::Yok;
};

// Bir kazazedenin çanta ünitesindeki kaydı ve cihazları.
struct Kazazede {
  bool turSecildi = false;  // yaş grubu (bulgular.yas) seçildi mi?
  Bulgular bulgular;        // şu anki bulgular; kazazedeGuncelle saniyede bir yeniler
  bool olculdu = false;       // en az bir ziyaret bitti
  uint32_t sonZiyaretMs = 0;  // son ziyaretin bittiği zaman
  // Son ziyaret bittiğindeki renk: sıra, kötüleşmeyi buna göre anlar. Kırmızı görülen
  // kazazede sonradan düzelirse sarı olur: yeniden kırmızı olunca personel yine çağrılır.
  Renk ziyaretRengi = Renk::Belirsiz;
  // Son ziyaret biterken nabız yoktu: geri gelirse sıra hemen gönderir (sira.h).
  bool ziyaretteNabizYok = false;
  // Son ziyaret biterken ya da ondan sonra nabız görüldü. Sonra yok olursa "durdu" demektir:
  // sıra hemen gönderir. Nabzı baştan beri olmayan için "durdu" denmez, personel onu öyle gördü.
  bool nabizVardi = false;
  bool nabizDurduGoruldu = false;  // nabız bir kez "yok" görüldü; bilgi olarak QR'a yazılır
  bool nabizsizUzun = false;       // nabız kMorMs süredir yok: mor. Nabız gelene kadar kalır
  // Personel bu cihazın ölçmediğini son ziyarette gördü (ör. parmak yaralı): yeniden
  // çağrılmaz. Yarıda bırakılan ziyarette ve iki değer de yokken işaretlenmez. Cihaz
  // ölçmeye başlayınca silinir. Bu bilgiler kayda yazılır.
  bool bilekSorunuGoruldu = false;
  bool parmakSorunuGoruldu = false;
  Bileklik bileklik;  // bilekteki cihaz: nabız
  Bileklik parmak;    // parmaktaki cihaz: oksijen; nabzı yalnız bilek cihazını denetler
  uint8_t oyku = 0;   // olay (düşme, yanık...): olay değerlerinin toplamı; rengi etkilemez, kayda girer
  Bilgi bilgi;        // söyledikleri (alerji, hastalık...); rengi etkilemez (bilgi.h)
  Gecmis gecmis;         // dakika kayıtları
  DakikaToplami dakika;  // sürmekte olan dakika
  DegerIzi nabizIzi;
  DegerIzi oksijenIzi;
  bool nabizsiz = false;       // nabız şu an yok, süresi sayılıyor
  uint32_t nabizsizBasMs = 0;
  Renk kotuRenk = Renk::Belirsiz;  // son kKotuRenkMs içindeki en kötü renk
  uint32_t kotuRenkMs = 0;         // en son ne zaman görüldü
  bool duzeliyor = false;      // kırmızı görülmüştü, şu an değil (kDuzelmeMs)
  uint32_t duzelmeBasMs = 0;
};

// Olay (kodda "oyku"): personelin gördüğü ya da duyduğu, ATT'nin bilmesi gereken olay. Rengi
// etkilemez (danışman: renk olaya değil iki değere bakar); kayda ve QR'a girer. Personel
// kol ünitesinden istediği an işaretler ya da kaldırır (ekranı 9. adımda). Liste öneri;
// danışman değiştirebilir.
enum class Oyku : uint8_t { Dusme, KafaCarpmasi, Bayilma, Enkaz, Yanik };
constexpr int kOykuSayisi = 5;

// Kayıtta olaylar tek bir sayıda tutulur: her olayın bir değeri var (1, 2, 4, 8, 16), sayı
// işaretli olayların değerlerinin toplamı. Ör. 9 = 1 + 8: düşme ve enkaz altında kalma.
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
//   - Bulguları, nabızsız geçen süreyi ve kesilme ipuçlarını yeniler.
//   - Her dakikanın sonunda dakika kaydını ekler. Dakikalar cihazlardan ilk okuma gelince
//     başlar. Nabız ve oksijen dakikanın ortalamasıdır (saniyede bir alınan değerlerin).
//   - Çağrılar bir süre kesilirse aradaki dakikalar boş kayıtla girer.
void kazazedeGuncelle(Kazazede& k, uint32_t simdiMs);

// Kazazedenin şu anki bulguları. Nabız bilekten, oksijen parmaktan. Bilek nabız bulamıyor ama
// parmak buluyorsa nabız durmamıştır, bilek cihazı kaymıştır: nabız "bilinmiyor" olur.
// Bilek cihazı yerinde değilken parmaktaki nabız kaybolursa nabız "yok" sayılır.
Bulgular anlikBulgular(const Kazazede& k, uint32_t simdiMs);

// Bilek cihazının durumu; kaydığı parmaktan anlaşılıyorsa "temas yok".
SensorDurumu bilekDurumu(const Kazazede& k, uint32_t simdiMs);

// Bilek (parmak) cihazı yerinde değil ya da değer veremiyor. Nabız yokken parmağın değer
// vermemesi cihaz sorunu değildir.
bool bilekOlcmuyor(const Kazazede& k, uint32_t simdiMs);
bool parmakOlcmuyor(const Kazazede& k, uint32_t simdiMs);

// Kazazedenin şu anki rengi. İlk ziyaret bitmeden bir değer eksikse kırmızı dışında renk
// verilmez: cihaz yeni takılmıştır, değeri birazdan gelir.
Karar kazazedeKarari(const Kazazede& k, uint32_t simdiMs);

enum class Ekran {
  Tur,        // yetişkin / çocuk / bebek
  SensorTak,  // bilek ve parmak cihazını tak
  Olcuyor,    // cihazların değeri bekleniyor
  Bitti
};

class Ziyaret {
 public:
  // Ziyaret başlar: personel kazazedenin bilekliğinin düğmesine bastı.
  Ziyaret(Kazazede& k, uint32_t simdiMs);

  // Personelin girişleri. Gösterilen ekrana uymayan giriş yok sayılır.
  void tur(Yas y, uint32_t simdiMs);  // Tur ekranında
  void atla(uint32_t simdiMs);        // her ekranda: ziyareti bitir
  // Her ekranda: yaş grubu yeniden sorulur (Tur ekranı). Seçilmeden ziyaret biterse eski
  // seçim kalır.
  void yasSor();

  // Sensörlerden gelen yeni okumalar için düzenli çağrılır (ör. saniyede bir).
  void guncelle(uint32_t simdiMs);

  Ekran ekran() const { return ekran_; }
  bool tekrar() const { return !ilk_; }  // tekrar ziyaret mi?

  // Ziyaret sürerken bir değer eksikse kırmızı dışında renk verilmez; bitince kazazedeKarari.
  Karar karar(uint32_t simdiMs) const;

 private:
  bool sensorlerTakildi(uint32_t simdiMs) const;
  void ilerle(uint32_t simdiMs);
  void bitir(uint32_t simdiMs, bool yarida = false);

  Kazazede& k_;
  bool ilk_;
  bool turSecildi_;
  bool yasSoruluyor_ = false;  // yaş grubu yeniden soruluyor
  uint32_t basMs_;  // ziyaretin başladığı an
  bool tekDeger_ = false;    // yalnız bir değer geldi, öteki bekleniyor
  uint32_t tekDegerMs_ = 0;  // ne zamandan beri
  Yas yas_;         // bu ziyarette seçilen (ya da kayıttaki) yaş grubu
  Ekran ekran_ = Ekran::Tur;
};
