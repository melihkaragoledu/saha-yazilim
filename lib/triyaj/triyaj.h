// Triyaj motoru: kazazedenin bulgularından bir renk çıkarır.
//
// Donanımdan bağımsızdır: sensör okumaz, ekrana yazmaz. Ölçülen bulguları alır; bir
// renk ve bu rengin sebebini döndürür. Bu yüzden bilgisayarda test edilir; ESP32'de de
// aynen çalışacak biçimde yazıldı.
//
// Bulgular farklı yerlerden ve farklı zamanlarda gelir: nabız bilekteki cihazdan, oksijen
// parmaktaki cihazdan. Motor her yeni bilgide yeniden çalıştırılır; o an bilinenlerle karar
// verir.
//
// Renk iki değerden çıkar: nabız ve oksijen (SpO2). Kazazedenin yarası ya da başına gelen
// olay rengi değiştirmez. Her değer normal, anormal ya da kritik sayılır:
//   - Nabız 15 dakikadır yok: mor (süreyi doktor söyledi). Daha kısaysa kırmızı.
//   - Bir değer kritik: kırmızı. Tek değer yeter.
//   - İki değer de normal: yeşil.
//   - Bir değer ölçülemiyorsa renk ötekinden çıkar; öteki normalse yeşil değil sarı olur,
//     çünkü ölçülemeyen değer kötü olabilir.
//   - İki değer de ölçülemiyor: belirsiz (gri).
//   - Diğer bütün durumlar: sarı.
// Nefes ölçümü (kanül ve maske) projeden doktorun görüşüyle çıktı (26 Aralık 2026 kararı).
// START'tan farkı: START nefese ve bilince de bakar, oksijene bakmaz.
//
// Nabız yoksa oksijen de ölçülemez: parmaktaki cihaz oksijeni nabız atışından hesaplar.
// "Nabız yok" yalnız cihaz takılıyken ve kesin olarak bulunamayınca verilir (bileklik.h).
// Morda ekranda "öldü" ya da "vefat" değil "yaşam belirtisi alınamadı" yazılır: ölüme doktor
// karar verir. Cihazlar takılı kalır; nabız dönerse renk de değişir.
//
// Sınırlar Esikler yapısında, kaynakları yanlarında:
//   Triage Sieve:      https://www.medicalalgorithms.com/triage-sieve
//   NEWS2:             https://pmc.ncbi.nlm.nih.gov/articles/PMC4890514/table/Tab1
//   Mayo Clinic:       https://www.mayoclinic.org/healthy-lifestyle/fitness/expert-answers/heart-rate/faq-20057979
//   PALS 2025, yavaş nabız: https://cpr.heart.org/-/media/CPR-Files/CPR-Guidelines-Files/2025-Accessible/Algorithm-PALS-Bradycardia-LngDscrp-250729-Ed.pdf
//   PALS 2025, hızlı nabız: https://cpr.heart.org/-/media/CPR-Files/CPR-Guidelines-Files/2025-Accessible/Algorithm-PALS-Tachyarrhythmia-LngDscrp-250729-Ed.pdf
//   Oksijen:           WHO, Pulse Oximetry Training Manual (her yaşta %95 ve üstü normal,
//                      %90'ın altı acil)
//   PALS 2015 tablosu: https://www.pedscases.com/sites/default/files/VitalSignsChart3.pdf
//
// Tırnak dolumuna bakılmaz: START 1996'da tırnak dolumu yerine bilek nabzını koydu
// (soğukta daha doğru). Nabzı bileklik ölçer.

#pragma once

enum class Renk {
  Yesil,
  Sari,
  Kirmizi,
  Mor,      // yaşam belirtisi yok: 15 dakikadır nabız yok
  Belirsiz  // iki değer de ölçülemiyor: renk verilemez
};

// Üç durumlu cevap: bir bulguya henüz bakılmadıysa "Bilinmiyor" kalır.
enum class Cevap { Bilinmiyor, Evet, Hayir };

// Kazazedenin yaş grubu; sınırlar buna göre seçilir. Personel kazazedenin görünüşüne
// göre seçer.
enum class Yas {
  Yetiskin,  // ortaokul öğrencileri de buraya girer
  Cocuk,     // yaklaşık 1-8 yaş (JumpSTART'ın yaş aralığı)
  Bebek      // 1 yaşından küçük
};

// Rengin sebebi ya da eksik bilginin yeri.
enum class Adim {
  Dolasim,  // nabız: var mı, dakikada kaç?
  Oksijen,  // SpO2
  Hicbiri
};

// Bir kazazedenin o anki bulguları. Bakılmayan her bulgu "bilinmiyor" ile başlar.
struct Bulgular {
  Yas yas = Yas::Yetiskin;  // personel seçer

  // Bilekteki cihaz ölçer. Cihaz emin değilse (kıpırdama, gevşek kayış, soğuk) Hayir değil
  // Bilinmiyor gelmeli.
  Cevap nabizVar = Cevap::Bilinmiyor;
  int nabizHizi = -1;  // dakikadaki nabız; -1 = ölçülmedi
  bool nabizsizUzun = false;  // nabız 15 dakikadır yok (akis.h, kMorMs)

  int spo2 = -1;       // parmaktaki cihaz ölçer: oksijen yüzdesi; -1 = ölçülmedi
};

// Bir değerin sınırları. Değer kritikAlt'tan küçük ya da kritikUst'ten büyükse
// kritik; normalAlt ile normalUst arasındaysa (ikisi de dahil) normal; değilse anormal.
struct Aralik {
  int kritikAlt;
  int normalAlt;
  int normalUst;
  int kritikUst;
};

// Bir sınır değişirse yalnızca burası değişir.
struct Esikler {
  // Yetişkin nabız: normal 60-100 (dinlenen yetişkin; Mayo Clinic). Kritik: 120'den fazla
  // (proje raporu) ya da 40 ve altı (raporda alt sınır yok; NEWS2'nin en yüksek puanı,
  // proje kararı).
  Aralik yetiskinNabiz{41, 60, 100, 120};

  // Çocuk nabız: kritik 60'tan az ya da 180 ve üstü (PALS 2025: nabız 60'tan azsa ve
  // dolaşım kötüyse kalp masajı başlar; çocukta 180 ve üstü SVT adlı ritim bozukluğu
  // sayılır). Normal: PALS 2015'te uyanıkken 1-2 yaş 98-140, 3-5 yaş 80-120, 6-11 yaş
  // 75-118.
  Aralik cocukNabiz{60, 75, 140, 179};

  // Bebek nabız: kritik 60'tan az ya da 220 ve üstü (PALS 2025; bebekte SVT sınırı 220).
  // Normal: PALS 2015'te uyanıkken 100-190.
  Aralik bebekNabiz{60, 100, 190, 219};

  // Oksijen, her yaşta: normal 95-100, kritik 90'dan az (WHO). Ölçüm yanılabilir (soğuk el,
  // kötü dolaşım).
  Aralik oksijen{90, 95, 100, 100};
};

// Bir değerin durumu.
enum class Durum { Bilinmiyor, Normal, Anormal, Kritik };

// İki değerin durumu ayrı ayrı; merkezin ekranında değerlerin yanında yazar.
struct DegerDurumlari {
  Durum nabiz;
  Durum oksijen;
};

// Motorun cevabı.
struct Karar {
  Renk renk;
  // Rengin sebebi; kayıtta yazılır ve ekranda gösterilir. Değerlerin sırası: nabız, oksijen.
  //   Mor ve kırmızı: kritik olan ilk değer (nabız yoksa Dolasim).
  //   Sarı: normal olmayan ilk değer; yoksa ölçülemeyen değer.
  //   Yeşil ve belirsiz: Hicbiri.
  Adim adim;
};

// Bulgulara bakıp kararı verir. Eşik verilmezse varsayılan eşikler kullanılır.
Karar triyaj(const Bulgular& b, const Esikler& e = Esikler{});

// Aynı kuralla her değerin durumu.
DegerDurumlari degerDurumlari(const Bulgular& b, const Esikler& e = Esikler{});

// Bir değer eksik mi? Nabız yoksa oksijen ölçülemez: o zaman eksik sayılmaz.
bool degerEksik(const Bulgular& b);

// Yaş grubunun sınırları.
const Aralik& nabizAraligi(Yas y, const Esikler& e);
