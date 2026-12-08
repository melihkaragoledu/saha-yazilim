// Triyaj motoru: kazazedenin bulgularından bir renk çıkarır.
//
// Donanımdan bağımsızdır: sensör okumaz, ekrana yazmaz. Ölçülen ve personelin
// girdiği bulguları alır; bir renk ve bu rengin sebebini döndürür. Bu yüzden hem
// bilgisayarda test edilir hem de ESP32'de aynen çalışır.
//
// Bulgular farklı yerlerden ve farklı zamanlarda gelir: nabız kazazede bilekliğinden,
// solunum solunum sensöründen, bilinç personelden. Motor her yeni bilgide yeniden
// çalıştırılır; o an bilinenlerle karar verir.
//
// Renk üç değerden çıkar: solunum, nabız ve bilinç. Kazazedenin yarası ya da olayın
// öyküsü rengi değiştirmez. Her değer normal, anormal ya da kritik sayılır:
//   - Nefes yok: tek başına kırmızı.
//   - Üç değer de kritik: kırmızı.
//   - Üç değer de normal: yeşil.
//   - Diğer bütün durumlar: sarı.
// Bu kurallar danışmanın kararıdır (6 Aralık 2026), START'tan farklıdır: START'ta
// değerlerden biri kritikse kazazede kırmızıdır ve yürüyebilen kazazede yeşildir.
// Siyah kategori yok: nefes almayan kazazede kırmızıdır.
//
// Sınırlar Esikler yapısında, kaynakları yanlarında. Kritik sınırlar triyaj
// şemalarından ve NEWS2'den, yetişkinin normal aralıkları danışmandan, çocuk ve
// bebeğin normal aralıkları PALS 2015'ten:
//   START, JumpSTART:  https://remm.hhs.gov/startadult.htm
//                      https://remm.hhs.gov/startpediatric.htm
//   Triage Sieve:      https://www.medicalalgorithms.com/triage-sieve
//   NEWS2:             https://pmc.ncbi.nlm.nih.gov/articles/PMC4890514/table/Tab1
//   PALS 2015 tablosu: https://www.pedscases.com/sites/default/files/VitalSignsChart3.pdf
//
// Eksik bilgi: renk o an bilinenlerle kesinleşiyorsa verilir. Örnek: kazazede nefes
// alıyor (hızı henüz ölçülmedi), nabzı anormal, bilinci açık. Ne yeşil ne kırmızı
// olabilir, demek ki sarı. Kesinleşmiyorsa renk "Belirsiz" olur.
//
// Tırnak dolumuna bakılmaz: START 1996'da tırnak dolumu yerine bilek nabzını koydu
// (soğukta daha doğru). Nabzı bileklik ölçer.

#pragma once

enum class Renk {
  Yesil,
  Sari,
  Kirmizi,
  Belirsiz  // bir bilgi eksik: renk henüz verilemez
};

// Üç durumlu cevap: bir bulguya henüz bakılmadıysa "Bilinmiyor" kalır.
enum class Cevap { Bilinmiyor, Evet, Hayir };

// Bilinç düzeyi (AVPU). Çocukta ve bebekte kullanılır.
enum class Avpu {
  Bilinmiyor,
  Uyanik,          // A: gözleri açık, uyanık
  Sese,            // V: sese tepki veriyor
  AgriyaUygun,     // P: ağrıya uygun tepki (ör. eli itiyor)
  AgriyaUygunsuz,  // P: ağrıya uygunsuz tepki (ör. kasılma)
  Tepkisiz         // U: hiçbir uyarana tepki yok
};

// Kazazedenin yaş grubu; normal aralıklar buna göre seçilir. Personel kazazedenin
// görünüşüne göre seçer.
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
  Bilinc,       // yetişkinde komuta uyma, çocukta ve bebekte AVPU
  Hicbiri
};

// Bir kazazedenin o anki bulguları. Bakılmayan her bulgu "bilinmiyor" ile başlar.
// Oksijen (SpO2), göz ve sıcaklık burada yok: rengi etkilemezler, kayda girerler.
struct Bulgular {
  Yas yas = Yas::Yetiskin;  // personel seçer

  // Solunum sensörü ölçer. Hava yolu açılınca nefes başlasa da başlamasa da kural
  // aynı: Hayir ise kırmızı.
  Cevap nefesAliyor = Cevap::Bilinmiyor;
  int solunumHizi = -1;  // dakikadaki nefes; -1 = ölçülmedi

  // Kazazede bilekliği ölçer. Sensör emin değilse (kıpırdama, gevşek kayış, soğuk)
  // Hayir değil Bilinmiyor gelmeli.
  Cevap nabizVar = Cevap::Bilinmiyor;
  int nabizHizi = -1;  // dakikadaki nabız; -1 = ölçülmedi

  Cevap komutaUyuyor = Cevap::Bilinmiyor;  // yetişkinde bilinç; personel girer
  Avpu avpu = Avpu::Bilinmiyor;            // çocukta ve bebekte bilinç; personel girer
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
  // Yetişkin nefes: normal 14-20 (danışman). Kritik: 10'dan az (Triage Sieve) ya da
  // 30'dan fazla (START).
  Aralik yetiskinSolunum{10, 14, 20, 30};
  // Yetişkin nabız: normal 80-100 (danışman). Kritik: 40 ve altı ya da 131 ve üstü
  // (NEWS2'nin en yüksek puanı).
  Aralik yetiskinNabiz{41, 80, 100, 130};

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
  // Rengin sebebi; kayıtta yazılır ve ekranda gösterilir.
  //   Kırmızı: nefes yoksa Solunum; üç değer de kritikse Hicbiri.
  //   Sarı: normal olmayan ilk değer (sıra: solunum, nabız, bilinç).
  //   Yeşil: Hicbiri.
  //   Belirsiz: bilgisi eksik ilk değer. Ekran bunu personelden ister.
  Adim adim;

  // Renk kırmızı değilken kritik bir değer varsa o değerin adımı, yoksa Hicbiri.
  // Renk değişmez; ekran "kritik değer" uyarısı gösterir, kazazede tekrar ölçüm
  // sırasında öne alınır. Birden fazla değer kritikse sıradaki ilki yazılır.
  Adim kritikUyari = Adim::Hicbiri;
};

// Bulgulara bakıp kararı verir. Eşik verilmezse varsayılan eşikler kullanılır.
Karar triyaj(const Bulgular& b, const Esikler& e = Esikler{});
