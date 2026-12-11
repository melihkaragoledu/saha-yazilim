// Triyaj motoru: kazazedenin bulgularından bir renk çıkarır.
//
// Donanımdan bağımsızdır: sensör okumaz, ekrana yazmaz. Ölçülen bulguları alır; bir
// renk ve bu rengin sebebini döndürür. Bu yüzden bilgisayarda test edilir; ESP32'de de
// aynen çalışacak biçimde yazıldı.
//
// Bulgular farklı yerlerden ve farklı zamanlarda gelir: nabız kazazede bilekliğinden,
// solunum solunum sensöründen, göz tepkisi göz modülünden. Motor her yeni bilgide
// yeniden çalıştırılır; o an bilinenlerle karar verir.
//
// Renk üç değerden çıkar: solunum, nabız ve göz bebeğinin ışığa tepkisi. Kazazedenin
// yarası ya da olayın öyküsü rengi değiştirmez. Her değer normal, anormal ya da kritik
// sayılır:
//   - Üçünde de yaşam belirtisi yok (nefes yok, nabız yok, göz tepkisi yok): mor.
//   - Bir değer kritik: kırmızı. Tek değer yeter.
//   - Üç değer de normal: yeşil.
//   - Diğer bütün durumlar: sarı.
// Kural proje raporundan alındı (10 Aralık 2026 kararı). START'tan farkları: START
// bilince de bakar (basit bir komuta uyuyor mu?); bizde bilinç sorusu yok, yerine göz
// tepkisi var. START'ta hava yolu açılınca da nefes almayan kazazede siyahtır; bizde
// kırmızıdır, mor için nabzın ve göz tepkisinin de olmaması gerekir.
//
// Mor yalnız üç değer de kesin olarak "yok" olduğunda verilir; sensör emin değilse
// verilmez. Ekranda "vefat" değil "yaşam belirtisi alınamadı" yazılır. Sensörler takılı
// kalır; bir belirti dönerse renk de değişir.
//
// Sınırlar Esikler yapısında, kaynakları yanlarında. Yetişkinin kritik sınırları
// rapordan ve NEWS2'den, yetişkinin normal aralıkları danışmandan, çocuk ve bebeğin
// kritik sınırları JumpSTART'tan, normal aralıkları PALS 2015'ten:
//   START, JumpSTART:  https://remm.hhs.gov/startadult.htm
//                      https://remm.hhs.gov/startpediatric.htm
//   Triage Sieve:      https://www.medicalalgorithms.com/triage-sieve
//   NEWS2:             https://pmc.ncbi.nlm.nih.gov/articles/PMC4890514/table/Tab1
//   PALS 2015 tablosu: https://www.pedscases.com/sites/default/files/VitalSignsChart3.pdf
//
// Eksik bilgi: bilinen bir değer kritikse renk hemen kırmızıdır. Kritik değer yoksa ve
// bir değer eksikse renk "Belirsiz" olur, çünkü eksik değer kritik çıkabilir. Örnek: göz
// henüz ölçülmedi; ekran göz tepkisinin ölçülmesini ister.
//
// Tırnak dolumuna bakılmaz: START 1996'da tırnak dolumu yerine bilek nabzını koydu
// (soğukta daha doğru). Nabzı bileklik ölçer.

#pragma once

enum class Renk {
  Yesil,
  Sari,
  Kirmizi,
  Mor,      // üç değerde de yaşam belirtisi yok
  Belirsiz  // bir bilgi eksik: renk henüz verilemez
};

// Üç durumlu cevap: bir bulguya henüz bakılmadıysa "Bilinmiyor" kalır.
enum class Cevap { Bilinmiyor, Evet, Hayir };

// Göz bebeğinin ışığa tepkisi. Göz modülü ölçer: beyaz ışık yanınca göz bebeğinin ne
// kadar ve ne hızla küçüldüğüne bakar. Seviyelerin kamerada hangi sayılarla ayrılacağı
// göz modülünün kodu yazılırken kaynaktan belirlenecek.
enum class GozTepkisi {
  Bilinmiyor,  // ölçülmedi ya da ölçüm emin değil
  Normal,      // hızla küçülüyor
  Gecikmeli,   // küçülüyor ama yavaş: sarı
  Zayif,       // çok az küçülüyor: kırmızı
  Yok          // hiç küçülmüyor: kırmızı; nefes ve nabız da yoksa mor
};

// Kazazedenin yaş grubu; sınırlar buna göre seçilir. Personel kazazedenin görünüşüne
// göre seçer.
enum class Yas {
  Yetiskin,  // ortaokul öğrencileri de buraya girer
  Cocuk,     // yaklaşık 1-8 yaş (JumpSTART'ın yaş aralığı)
  Bebek      // 1 yaşından küçük
};

// Rengin sebebi ya da eksik bilginin yeri.
enum class Adim {
  Solunum,      // nefes alıyor mu?
  SolunumHizi,  // dakikadaki nefes
  Dolasim,      // nabız: var mı, dakikada kaç?
  Goz,          // göz bebeğinin ışığa tepkisi
  Hicbiri
};

// Bir kazazedenin o anki bulguları. Bakılmayan her bulgu "bilinmiyor" ile başlar.
// Oksijen (SpO2) ve sıcaklık burada yok: rengi etkilemezler, kayda girerler.
struct Bulgular {
  Yas yas = Yas::Yetiskin;  // personel seçer

  // Solunum sensörü ölçer. Hayir ise kırmızı (göz ve nabız da yoksa mor).
  Cevap nefesAliyor = Cevap::Bilinmiyor;
  int solunumHizi = -1;  // dakikadaki nefes; -1 = ölçülmedi
  // Nefes bir kez durduysa, yeniden başlasa da kırmızı kalır (START: hava yolu açılınca
  // nefes alan kazazede kırmızıdır). Mor için ise nefesin şu an da olmaması gerekir.
  bool nefesDurdu = false;

  // Kazazede bilekliği ölçer. Sensör emin değilse (kıpırdama, gevşek kayış, soğuk)
  // Hayir değil Bilinmiyor gelmeli.
  Cevap nabizVar = Cevap::Bilinmiyor;
  int nabizHizi = -1;  // dakikadaki nabız; -1 = ölçülmedi

  GozTepkisi gozTepkisi = GozTepkisi::Bilinmiyor;  // göz modülü ölçer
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
  // Yetişkin nefes: normal 14-20 (danışman). Kritik: 10'dan az ya da 30'dan fazla
  // (proje raporu; START ve Triage Sieve ile aynı).
  Aralik yetiskinSolunum{10, 14, 20, 30};
  // Yetişkin nabız: normal 80-100 (danışman). Kritik: 120'den fazla (proje raporu) ya da
  // 40 ve altı (raporda alt sınır yok; NEWS2'nin en yüksek puanı, proje kararı).
  Aralik yetiskinNabiz{41, 80, 100, 120};

  // Çocuk nefes: kritik 15'ten az ya da 45'ten fazla (JumpSTART). Normal: PALS 2015'te
  // 1-2 yaş 22-37, 3-5 yaş 20-28, 6-11 yaş 18-25; çocuk grubu hepsini kapsar.
  Aralik cocukSolunum{15, 18, 37, 45};
  // Çocuk nabız: JumpSTART nabız hızına bakmaz, yalnızca "nabız yok" kritiktir (0 ve
  // 1000: hızda kritik sınır yok). Normal: PALS 2015'te uyanıkken 1-2 yaş 98-140,
  // 3-5 yaş 80-120, 6-11 yaş 75-118.
  Aralik cocukNabiz{0, 75, 140, 1000};

  // Bebek nefes: kritik sınırlar JumpSTART'ınki. PALS 2015'te bebekte 30-53 normal,
  // ama 45'in üstü JumpSTART'ta kritik olduğu için normal aralık 30-45 (proje kararı).
  Aralik bebekSolunum{15, 30, 45, 45};
  // Bebek nabız: normal PALS 2015'te uyanıkken 100-190. Hızda kritik sınır yok.
  Aralik bebekNabiz{0, 100, 190, 1000};
};

// Motorun cevabı.
struct Karar {
  Renk renk;
  // Rengin sebebi; kayıtta yazılır ve ekranda gösterilir. Değerlerin sırası: solunum,
  // nabız, göz.
  //   Mor: Hicbiri.
  //   Kırmızı: kritik olan ilk değer (nefes yoksa Solunum).
  //   Sarı: normal olmayan ilk değer.
  //   Yeşil: Hicbiri.
  //   Belirsiz: bilgisi eksik ilk değer. Ekran bunu ister.
  Adim adim;
};

// Bulgulara bakıp kararı verir. Eşik verilmezse varsayılan eşikler kullanılır.
Karar triyaj(const Bulgular& b, const Esikler& e = Esikler{});
