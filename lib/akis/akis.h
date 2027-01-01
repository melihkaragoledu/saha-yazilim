// Kazazedenin kaydı ve personelin ona bakması.
//
// Her kazazedenin iki cihazı var: parmakta parmak cihazı (nabız ve oksijen),
// bilekte bileklik (yedek nabız; parmak cihazı ona kabloyla bağlı).
// İkisi ilk bakışta takılır ve ATT gelene kadar sürekli ölçer. Personel ölçüm yapmaz.
//
// Personel bir kazazedeye bakınca tabletteki "Bakış" sayfasında (donanim/merkez/ekran.h):
//   1. Yaş grubunu seçer: yetişkin / çocuk / bebek. Yanlış seçildiyse ötekine dokunur.
//   2. Gördüyse olayı işaretler (düşme, yanık...). Zorunlu değil.
//   3. Cihazları takar, değerlere bakar, "Baktım"a basar.
// Her dokunuş hemen kayda yazılır: personel acil çağrılırsa bırakıp gider, sonra sürer.
//
// "Baktım" denene kadar bir değer eksikse kırmızı dışında renk verilmez: cihaz yeni
// takılmıştır. Renk kırmızıysa öteki değer beklenmeden "Baktım" denebilir (START: "etiketle ve
// geç"). "Baktım"dan sonra gelmeyen değer "ölçülemedi" sayılır.

#pragma once

#include <cstdint>

#include "bileklik.h"
#include "bilgi.h"
#include "triyaj.h"

// Değerler ATT gelene kadar 1 dakikalık pencerelerle kaydedilir (danışman).
constexpr int32_t kDakikaMs = 60000;

// Nabız bu kadar süre kesintisiz yoksa renk mor olur (süreyi doktor söyledi, Aralık 2026).
constexpr int32_t kMorMs = 15 * 60000;

// Renk hemen değişir. Değer tam sınırda oynarken personel durmadan çağrılmasın diye: kırmızı
// görülen kazazede ancak bu kadar süre kırmızı kalmazsa "düzeldi" sayılır (proje kararı).
constexpr int32_t kDuzelmeMs = 2 * 60000;

// Aynı sebeple: personel gelene kadar renk düzeldiyse bakışa son bir dakikanın en kötü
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

// Bir kazazedenin merkezdeki kaydı ve cihazları.
struct Kazazede {
  bool turSecildi = false;  // yaş grubu (bulgular.yas) seçildi mi?
  Bulgular bulgular;        // şu anki bulgular; kazazedeGuncelle saniyede bir yeniler
  bool olculdu = false;       // personel en az bir kez "Baktım" dedi
  uint32_t sonBakisMs = 0;  // son bakışın zamanı
  // Son bakıştaki renk: sıra, kötüleşmeyi buna göre anlar. Kırmızı görülen
  // kazazede sonradan düzelirse sarı olur: yeniden kırmızı olunca personel yine çağrılır.
  Renk bakisRengi = Renk::Belirsiz;
  // Son bakışta nabız yoktu: geri gelirse sıra hemen gönderir (sira.h).
  bool bakistaNabizYok = false;
  // Son bakışta ya da ondan sonra nabız görüldü. Sonra yok olursa "durdu" demektir:
  // sıra hemen gönderir. Nabzı baştan beri olmayan için "durdu" denmez, personel onu öyle gördü.
  bool nabizVardi = false;
  bool nabizDurduGoruldu = false;  // nabız bir kez "yok" görüldü; bilgi olarak QR'a yazılır
  bool nabizsizUzun = false;       // nabız kMorMs süredir yok: mor. Nabız gelene kadar kalır
  // Personel bu cihazın ölçmediğini son bakışta gördü (ör. parmak yaralı): yeniden
  // çağrılmaz. İki değer de yokken ya da cihaz yeni takılmış, ilk değeri bekleniyorken
  // işaretlenmez. Cihaz ölçmeye başlayınca silinir. Bu bilgiler kayda yazılır.
  bool bilekSorunuGoruldu = false;
  bool parmakSorunuGoruldu = false;
  Bileklik bileklik;  // bilekteki sensör: yedek nabız
  Bileklik parmak;    // parmaktaki sensör: nabız ve oksijen
  uint8_t oyku = 0;   // olay (düşme, yanık...): olay değerlerinin toplamı; rengi etkilemez, kayda girer
  Bilgi bilgi;        // söyledikleri (alerji, hastalık...); rengi etkilemez (bilgi.h)
  Gecmis gecmis;         // dakika kayıtları
  DakikaToplami dakika;  // sürmekte olan dakika
  // Son ölçülen değerler: değer gelmeyince ekranda ve QR'da yazılır; -1 = hiç ölçülmedi.
  int sonNabiz = -1;
  int sonOksijen = -1;
  bool nabizsiz = false;       // nabız şu an yok, süresi sayılıyor
  uint32_t nabizsizBasMs = 0;
  Renk kotuRenk = Renk::Belirsiz;  // son kKotuRenkMs içindeki en kötü renk
  uint32_t kotuRenkMs = 0;         // en son ne zaman görüldü
  bool duzeliyor = false;      // kırmızı görülmüştü, şu an değil (kDuzelmeMs)
  uint32_t duzelmeBasMs = 0;
};

// Olay (kodda "oyku"): personelin gördüğü ya da duyduğu, ATT'nin bilmesi gereken olay. Rengi
// etkilemez (danışman: renk olaya değil iki değere bakar); kayda ve QR'a girer. Personel
// tabletteki Bakış sayfasından istediği an işaretler ya da kaldırır. Liste öneri;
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

// Merkez her kazazede için saniyede bir çağırır:
//   - Bulguları, nabızsız geçen süreyi ve son ölçülen değerleri yeniler.
//   - Her dakikanın sonunda dakika kaydını ekler. Dakikalar cihazlardan ilk okuma gelince
//     başlar. Nabız ve oksijen dakikanın ortalamasıdır (saniyede bir alınan değerlerin).
//   - Çağrılar bir süre kesilirse aradaki dakikalar boş kayıtla girer.
void kazazedeGuncelle(Kazazede& k, uint32_t simdiMs);

// Kazazedenin şu anki bulguları. Oksijen parmaktan. Nabızda öncelik parmağın, bilek yedek
// (karar, 2 Ocak 2027):
//   - Parmak nabız buluyorsa onunki, bulamıyorsa bileğinki alınır. Parmak o an ölçemiyor,
//     yalnız eski değeri duruyorsa ve bilek ölçüyorsa bileğinki alınır.
//   - Biri nabız bulduğu sürece nabız "yok" denmez.
//   - İkisi de bulamıyorsa: bilek "yok" diyorsa yoktur. Bilek takılı değilse, parmağın daha önce
//     bulduğu nabzı kaybetmesi yeter. Parmak baştan beri bulamadıysa (soğuk el) bilinmiyor.
Bulgular anlikBulgular(const Kazazede& k, uint32_t simdiMs);

// Bilek cihazının durumu; kaydığı parmaktan anlaşılıyorsa "temas yok".
SensorDurumu bilekDurumu(const Kazazede& k, uint32_t simdiMs);

// Bilek (parmak) cihazı yerinde değil ya da değer veremiyor; nabız ötekinden gelse de. Nabız yokken parmağın değer
// vermemesi cihaz sorunu değildir.
bool bilekOlcmuyor(const Kazazede& k, uint32_t simdiMs);
bool parmakOlcmuyor(const Kazazede& k, uint32_t simdiMs);

// Kazazedenin şu anki rengi. İlk bakış bitmeden bir değer eksikse kırmızı dışında renk
// verilmez: cihaz yeni takılmıştır, değeri birazdan gelir.
Karar kazazedeKarari(const Kazazede& k, uint32_t simdiMs);

// Personel yaş grubunu seçti (ya da düzeltti). Hemen kayda: sınırlar yaşa göre değişir.
void yasSec(Kazazede& k, Yas yas);

// Personel "Baktım"a bastı: kazazedeyi bu hâlde gördü. Sıradaki çağrılar buna göre (sira.h).
void bakildi(Kazazede& k, uint32_t simdiMs);
