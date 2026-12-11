// Hazır senaryolar. Açıklama senaryolar.h dosyasının başında.

#include "senaryolar.h"

namespace {

Fizyoloji fizyoloji(int nefes, int nabiz, int spo2, GozTepkisi goz = GozTepkisi::Normal) {
  Fizyoloji f;
  f.nefes = nefes;
  f.nabiz = nabiz;
  f.spo2 = spo2;
  f.goz = goz;
  return f;
}

SanalKazazede kazazede(const char* ad, Yas yas, const Fizyoloji& f) {
  SanalKazazede k;
  k.ad = ad;
  k.yas = yas;
  k.bas = f;
  return k;
}

uint8_t oyku(Oyku a) { return kOykuDegeri[static_cast<int>(a)]; }

Senaryo deprem() {
  Senaryo s;
  s.ad = "deprem";
  s.tarif = "Deprem: 10 kazazede, tek personel, ATT 40. dakikada.";
  s.ayar.attMs = dakika(40);
  std::vector<SanalKazazede>& v = s.kazazedeler;

  // Yeşil: üç değer normal.
  v.push_back(kazazede("bacağı kırık", Yas::Yetiskin, fizyoloji(16, 88, 98)));
  v.back().oyku = oyku(Oyku::Dusme);

  // Sarı: nabız yüksek.
  v.push_back(kazazede("başı kanıyor", Yas::Yetiskin, fizyoloji(18, 112, 97)));
  v.back().oyku = oyku(Oyku::Dusme) + oyku(Oyku::KafaCarpmasi);

  // Kırmızı: nefes yok.
  v.push_back(kazazede("nefes almıyor", Yas::Yetiskin, fizyoloji(0, 38, 75, GozTepkisi::Zayif)));
  v.back().oyku = oyku(Oyku::Enkaz);

  // İç kanama: 6. dakikadan 20. dakikaya nefes ve nabız yükselir, oksijen düşer;
  // 22. dakikada göz tepkisi zayıflar.
  {
    SanalKazazede k = kazazede("iç kanama", Yas::Yetiskin, fizyoloji(20, 100, 96));
    k.degis(dakika(6), dakika(20), fizyoloji(34, 140, 88));
    k.degis(dakika(22), dakika(22), fizyoloji(34, 140, 88, GozTepkisi::Zayif));
    k.oyku = oyku(Oyku::Enkaz);
    v.push_back(k);
  }

  // Çocuk: maske istemiyor.
  v.push_back(kazazede("korkmuş çocuk", Yas::Cocuk, fizyoloji(28, 120, 98)));
  v.back().maskeTakilabilir = false;

  // Bebek: nefesi dakikada 52, kritik: kırmızı.
  v.push_back(kazazede("bebek", Yas::Bebek, fizyoloji(52, 160, 95)));

  // Bilekliği 12. dakikada gevşer.
  v.push_back(kazazede("kolu sıkışmış", Yas::Yetiskin, fizyoloji(17, 92, 97)));
  v.back().arizaEkle(dakika(12), Ariza::BileklikCikti);
  v.back().oyku = oyku(Oyku::Enkaz);

  // Sarı (nefes 24); 18. dakikada nefesi durur (kırmızı). 21. dakikada nabzı da durur,
  // göz tepkisi kaybolur: personel gözü sonraki ziyarette ölçünce mor.
  {
    SanalKazazede k = kazazede("göğsü ezilmiş", Yas::Yetiskin, fizyoloji(24, 108, 94));
    k.degis(dakika(18), dakika(18), fizyoloji(0, 108, 94));
    Fizyoloji yasamBelirtisiYok = fizyoloji(0, 0, 94, GozTepkisi::Yok);
    yasamBelirtisiYok.gozHareket = 0;  // maske de göz hareketi görmez
    k.degis(dakika(21), dakika(21), yasamBelirtisiYok);
    k.oyku = oyku(Oyku::Enkaz);
    v.push_back(k);
  }

  // 8. dakikadan 3 dakika kıpırdar: bileklik okumaları bozulur.
  v.push_back(kazazede("huzursuz", Yas::Yetiskin, fizyoloji(18, 95, 97)));
  v.back().arizaEkle(dakika(8), Ariza::Kipirdama, dakika(3));

  // Sarı (nefes 22); solunum sensörünün pili 25. dakikada biter.
  v.push_back(kazazede("kolu yanık", Yas::Yetiskin, fizyoloji(22, 98, 96)));
  v.back().arizaEkle(dakika(25), Ariza::SolunumPilBitti);
  v.back().oyku = oyku(Oyku::Yanik);
  return s;
}

Senaryo okul() {
  Senaryo s;
  s.ad = "okul";
  s.tarif = "Okul: bayılan öğrenci, ATT 12. dakikada.";
  s.ayar.attMs = dakika(12);
  // Nabzı yavaş (sarı); 2. dakikadan 8. dakikaya düzelir (yeşil).
  SanalKazazede k = kazazede("bayılan öğrenci", Yas::Yetiskin, fizyoloji(16, 52, 98));
  k.degis(dakika(2), dakika(8), fizyoloji(16, 84, 98));
  k.oyku = oyku(Oyku::Bayilma);
  s.kazazedeler.push_back(k);
  return s;
}

Senaryo kalabalik() {
  Senaryo s;
  s.ad = "kalabalik";
  s.tarif = "Kalabalık: 12 kazazede, kitte 10 bileklik, ATT 30. dakikada.";
  s.ayar.attMs = dakika(30);
  static const char* adlar[12] = {"yaralı 1", "yaralı 2", "yaralı 3", "yaralı 4",
                                  "yaralı 5", "yaralı 6", "yaralı 7", "yaralı 8",
                                  "yaralı 9", "yaralı 10", "yaralı 11", "yaralı 12"};
  for (int i = 0; i < 12; ++i) {
    // Sırayla yeşil ve sarı (nabız 110).
    int nabiz = 110;
    if (i % 2 == 0) nabiz = 85;
    s.kazazedeler.push_back(kazazede(adlar[i], Yas::Yetiskin, fizyoloji(16, nabiz, 97)));
  }
  return s;
}

}  // namespace

std::vector<Senaryo> senaryolar() { return {deprem(), okul(), kalabalik()}; }
