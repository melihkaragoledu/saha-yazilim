// Solunum sensörü: ağız ve burun kanülüyle nefes ölçümü.
//
// Her kazazedenin kendi sensörü vardır (danışman kararı, 6 Aralık 2026): ilk
// ziyarette takılır, ATT gelene kadar kazazedede kalır ve sürekli ölçer.
// Donanımdan bağımsızdır: sürücü (donanım gelince yazılacak) saniyede bir durum
// okuması ve algıladığı her nefes için bir okuma verir.
//
// Kurallar (süreler varsayılan ayarlarla):
//   - Ölçüm sensör takılınca başlar. Nefesler 1 dakikalık pencerelerde sayılır: her
//     dakikanın sonunda o dakikanın nefes sayısı kaydedilir ve sayım sıfırdan başlar
//     (danışmanın 1 dakikalık pencereleri).
//   - İlk değer için bir dakika beklenmez: takıldıktan sonraki ilk 30 saniyedeki
//     nefesler ikiyle çarpılır (elle saymadaki gibi). Sonraki değerler tam
//     dakikalardan gelir.
//   - Nefes alıyor: en az 2 nefes algılandı.
//   - Nefes yok: sensör takılıyken 20 saniye hiç nefes algılanmadı. Bu karar dakikanın
//     bitmesini beklemez, hemen verilir. Bebeklerde 20 saniyeden kısa duraklamalar
//     normal olabilir; yetişkinde 20 saniyelik duraklama zaten kritiktir (dakikada
//     10'dan az nefes).
//   - Nefes yeniden başlarsa (aralarında 20 saniye nefessizlik olmayan en az 2 nefes)
//     sensör yine "nefes alıyor" der; nefes hızı sıradaki dakikanın sonunda gelir.
//     Aralarında 20 saniye olan tek tük nefesler (iç çekme, agonal solunum) sayılmaz:
//     kazazede "nefes yok" kalır. Kazazedenin kaydında "nefes yok görüldü" kalır:
//     START'ta hava yolu açılınca nefes alan kazazede de kırmızıdır.
//   - Sensör çıkınca son değerler kalır, durum "temas yok" olur. Yeniden takılınca ya da
//     okumalar 5 saniyeden uzun kesilince ölçüm baştan başlar: ilk değer yine 30
//     saniyede gelir, yarım kalan dakika kaydedilmez. Sensör çıkıkken "nefes yok" denmez.
//   - Birbirine 0,6 saniyeden yakın iki nefes tek nefes sayılır (aynı nefesin iki kez
//     algılanması; dakikada 100'ün üstü).
//   - Düzensiz nefes: biten dakikada en az 4 nefes varken iki nefes arasındaki en uzun
//     süre, o dakikanın ortalama nefes arasının (60 saniye / nefes sayısı) 2 katından
//     uzunsa o dakika "düzensiz" sayılır. Örnek: dakikada 30 nefeste ortalama ara 2
//     saniye; 4 saniyeden uzun bir duraklama düzensizdir. JumpSTART yalnız "düzensiz"
//     der, sayı vermez; bu ölçü proje kararı, mankende denenecek. Renge yalnız çocukta
//     ve bebekte girer (triyaj.h). "Nefes yok" sürerken düzensiz denmez.
//
// Sensör ağızdan ve burundan alınan nefesi birlikte ölçer (proje kararı): yalnızca
// burundan ölçen sensör, ağzından nefes alan kazazedeyi "nefes yok" gösterir. Kanülde ağız
// ve burun için iki termistör var (ntc.h); aynı nefesi ikisinin birden algılaması 0,6
// saniye kuralıyla tek nefes sayılır. İkisinin aynı nefesi 0,6 saniyeden daha arayla
// görmediği donanımda denenecek (açık konu). Bu sensörde "kararsız" durumu yok.

#pragma once

#include <cstdint>

#include "sensor.h"
#include "triyaj.h"  // Cevap

struct KanulOkuma {
  uint32_t zamanMs = 0;  // çanta ünitesinin saatine göre okuma zamanı
  bool takili = false;   // sensör yerinde mi? Sensör bunu bilemiyorsa sürücü hep true verir.
  bool nefes = false;    // bu anda bir nefes algılandı mı?
};

struct KanulAyarlari {
  int32_t pencereMs = 60000;     // nefesler 1 dakikalık pencerelerde sayılır
  int32_t ilkOlcumMs = 30000;    // ilk değer: takıldıktan sonraki 30 saniye
  int32_t apneMs = 20000;        // bu süre hiç nefes algılanmazsa "nefes yok"
  int32_t enKisaAralikMs = 600;  // bundan yakın iki nefes tek nefes sayılır
  int32_t kayipMs = 5000;        // bu süre okuma gelmezse sensör kayıp sayılır
  int enAzNefes = 2;             // "nefes alıyor" için gereken nefes sayısı
  int duzensizKat = 2;           // en uzun ara, ortalama aranın bu katından uzunsa düzensiz
  int duzensizEnAzNefes = 4;     // dakikada bundan az nefes varsa düzene bakılmaz
};

// Biten bir 1 dakikalık pencere. Kazazedenin kaydına girer.
struct SolunumDakikasi {
  uint32_t bitisMs = 0;   // pencerenin bittiği an
  int nefes = 0;          // pencerede sayılan nefes: dakikadaki nefes
  bool nefesYok = false;  // pencerenin bir anında "nefes yok" kararı vardı
  bool duzensiz = false;  // pencerede nefes düzensizdi
};

class Kanul {
 public:
  explicit Kanul(const KanulAyarlari& ayar = KanulAyarlari{});

  // Sensör yeni bir kazazedeye takıldı (yeni olay): önceki ölçümler ve dakikalar silinir.
  void baslat();

  // Yeni okuma. Okumalar zaman sırasıyla gelmeli; sondakinden eski okuma yok sayılır.
  void ekle(const KanulOkuma& o);

  SensorDurumu durum(uint32_t simdiMs) const;
  Cevap nefesAliyor() const;  // triyaj motorundaki Bulgular::nefesAliyor
  bool nefesSezildi() const { return oturumNefes_ > 0; }  // takıldığından beri en az bir nefes
  int solunumHizi() const;    // en son ölçülen dakikadaki nefes; -1 = henüz yok ya da nefes yok
  bool tamam() const;         // bir değer var: nefes hızı ölçüldü ya da nefes yok
  bool duzensiz() const;      // son biten dakikada nefes düzensizdi (nefes yokken false)

  // Biten pencereler. dakikaSayisi her pencere bitince bir artar; kayıt bunu izler.
  int dakikaSayisi() const { return dakikaSayisi_; }
  const SolunumDakikasi& sonDakika() const { return sonDakika_; }

 private:
  void oturumBaslat(uint32_t zamanMs);
  // ekle()'nin adımları; t okumanın zamanı.
  void pencereyiKapat(uint32_t t);
  void nefesSay(uint32_t t);
  void nefesYokDenetle(uint32_t t);
  void ilkDegeriVer(uint32_t t);

  KanulAyarlari ayar_;
  bool okumaVar_ = false;
  uint32_t sonMs_ = 0;   // son okumanın zamanı
  bool takili_ = false;  // son okumada sensör takılı mıydı?

  // Oturum: sensör takıldığından (ya da okumalar kesildikten sonra geri geldiğinden) beri.
  uint32_t oturumBasMs_ = 0;
  uint32_t pencereBasMs_ = 0;  // sürmekte olan pencerenin başı
  uint32_t sonNefesMs_ = 0;    // son sayılan nefesin zamanı
  int oturumNefes_ = 0;        // oturum başından beri sayılan nefes
  int pencereNefes_ = 0;       // sürmekte olan penceredeki nefes
  int ilkNefes_ = 0;           // oturumun ilk ilkOlcumMs'sindeki nefes
  bool ilkDegerVerildi_ = false;
  bool pencereNefesYok_ = false;  // sürmekte olan pencerede "nefes yok" görüldü
  bool nefesGoruldu_ = false;
  bool apne_ = false;          // "nefes yok" kararı sürüyor
  int apneSonrasiNefes_ = 0;   // "nefes yok" kararından (ya da son 20 saniyelik nefessizlikten) sonra sayılan nefes
  int hiz_ = -1;
  int32_t pencereEnUzunAra_ = 0;  // sürmekte olan pencerede iki nefes arasındaki en uzun süre
  bool duzensiz_ = false;

  int dakikaSayisi_ = 0;
  SolunumDakikasi sonDakika_;
};
