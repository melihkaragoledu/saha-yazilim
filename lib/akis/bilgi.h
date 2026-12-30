// Bilgiler: konuşabilen kazazedenin söyledikleri (alerji, hastalık, ilaç...).
//
// Herkese bakıldıktan sonra, ATT gelene kadar personel merkezin ekranından sorar ve düğmelere
// basar; yazı yazılmaz. Sorular ilk yardımda bilinen SAMPLE listesindendir (şikâyet, alerji,
// ilaç, geçmiş hastalık, son yemek, olay); "olay" zaten personel bilekliğinden işaretlenir.
// Önemli olanlar başta: sorular yarıda kalırsa en azından onlar bilinsin (proje kararı,
// 30 Aralık 2026). Seçenekler öneri; doktorun görüşüyle değişebilir.
//
// Kurallar:
//   - Bilgiler rengi etkilemez. Cihaz tavsiye vermez, yalnız söyleneni gösterir.
//   - "Yok", "bilmiyor" ve "sorulmadı" ayrı ayrı yazılır, karışmaz.
//   - Aynı düğmeye yeniden basınca seçim kalkar. Her dokunuş hemen kaydedilir: personel
//     çağrıya giderse girilenler kaybolmaz, kalınan yerden sürer.
//   - Kişisel sağlık bilgisidir: olay bitince arşive yazılmaz (kayit.h).

#pragma once

#include <cstdint>

enum class Soru { Alerji, Hastalik, Ilac, Sikayet, Hamilelik, SonYemek };
constexpr int kSoruSayisi = 6;
constexpr int kSecenekEnFazla = 9;

struct SoruTanimi {
  const char* soru;  // ekranda sorulan
  const char* ad;    // özette ve QR'da
  int adet;          // seçenek sayısı
  const char* secenek[kSecenekEnFazla];
  bool cok;          // birden çok seçilebilir
  bool yokVar;       // "Yok" düğmesi var
};

const SoruTanimi& soruTanimi(int soru);

enum class Konusma { Sorulmadi, Evet, Hayir };
enum class SoruDurumu { Sorulmadi, Yok, Bilmiyor, Secildi };

// Bir sorunun cevabı.
struct SoruCevabi {
  SoruDurumu durum = SoruDurumu::Sorulmadi;
  bool secili[kSecenekEnFazla] = {};
};

struct Bilgi {
  Konusma konusma = Konusma::Sorulmadi;
  SoruCevabi cevap[kSoruSayisi];
  bool bitti = false;   // "Kaydet"e basıldı ya da kazazede konuşamıyor
  int ertelendi = 0;    // kaç kez "Sonra sor" dendi: az ertelenen önce sorulur
  int kalinan = 0;      // kalınan soru; kSoruSayisi = özet
  uint32_t zamanMs = 0; // son değişiklik
};

// Personel bir seçeneğe dokundu: seçili değilse seçilir, seçiliyse kalkar.
void secenekDokun(Bilgi& b, int soru, int secenek, uint32_t simdiMs);
// "Yok" ya da "Bilmiyor" düğmesine dokundu: ötekiler kalkar; yeniden dokununca bu da kalkar.
void durumDokun(Bilgi& b, int soru, SoruDurumu d, uint32_t simdiMs);
// "Konuşabiliyor mu?" Hayır denince sorular kapanır; önceden söyledikleri silinmez.
void konusmaYaz(Bilgi& b, bool konusuyor, uint32_t simdiMs);

// Cevap yazı olarak: "Şeker, Kalp", "Yok", "Bilmiyor" ya da "sorulmadı".
void cevapYazisi(const Bilgi& b, int soru, char* s, int boyut);
// En az bir soru cevaplandı mı?
bool cevapVar(const Bilgi& b);
// Kazazede bir alerjisi olduğunu söyledi.
bool alerjiVar(const Bilgi& b);
