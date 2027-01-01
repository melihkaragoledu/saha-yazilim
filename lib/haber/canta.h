// Merkezin (tablet) hesap kısmı: kitteki bütün kazazedelerin kaydı.
//
// Bilekliklerden gelen mesajları kazazedelerin kaydına işler, personelin tabletteki
// dokunuşlarını kayda yazar, bilekliklere gidecek mesajları hazırlar. Donanımdan bağımsızdır:
// gelen her mesaj mesajAl() ile verilir, saniyede bir saniye() çağrılır. Mesajları Wi-Fi ile
// göndermek ve ekranı çizmek donanim/merkez'de. Bilgisayarda test edilir; simülatör de bunu
// kullanır. ("Çanta" eski ad: merkez ilk tasarımda sırt çantasındaydı.)
//
// Kurallar:
//   - Bozuk mesaj, başka kitin mesajı ya da kitte olmayan kazazedenin mesajı yok sayılır.
//   - Sıradaki kazazedenin (sira.h) bilekliği yanıp söner; personel onu kolay bulur.
//   - Kullanımdaki her bilekliğe saniyede bir durumu gider: renk ve değerler.
//   - Bilekliğin düğmesine basılınca tablette o kazazedenin Bakış sayfası açılır.
//   - Bul: personel tablette "Bul"a basınca o kazazedenin bilekliği yanıp söner. Aynı anda tek
//     bileklik aranır ve o sırada sıradakinin bilekliği yanıp sönmez, karışmasın. Düğmeye
//     yeniden basılınca, bilekliğin düğmesine basılınca, "Baktım" denince ya da kBulMs geçince
//     biter (proje kararı, 2 Ocak 2027).
//   - Yeni olay: ekrandan, "Emin misiniz?" sorusundan sonra istenir. Kit boşalır. Eski olayın
//     kaydı önce arşive yazılır (kayit.h, arsivAdiBul; donanim/merkez/main.cpp), silinmez.
//   - Gidilecek kimse kalmayınca tablet "Başka kazazede var mı?" diye sorar. Personel "yok"
//     derse bilgi sorularına geçilir. Yeni bir bileklik takılırsa sonra yeniden sorulur.
//   - Bilgiler (bilgi.h): sıradaki kazazedenin alerjisi, hastalığı... sorulur. Çağrı çıkarsa
//     çağrı öne geçer, sonra sıra yeniden seçilir.
//   - Yeniden açılış: kayıt yüklendikten sonraki ilk dakika sıraya sensör sorunu
//     girmez: bileklikler Wi-Fi'ye yeniden bağlanır, değerler ve renkler yeniden gelir
//     (proje kararı, 11 Aralık 2026).

#pragma once

#include <cstdint>

#include "kayit.h"
#include "mesaj.h"
#include "sira.h"

// Yeniden açılışta beklenen süre.
constexpr int32_t kAcilisBeklemeMs = 60000;

// "Bul"a basılınca bilekliğin en uzun yanıp sönme süresi.
constexpr int32_t kBulMs = 2 * 60000;

// Personelin sıradaki işi. Üçünden en çok biri dolu: gidilecek kazazede, "başka kazazede var
// mı?" sorusu, bilgileri sorulacak kazazede.
struct EkranBilgisi {
  bool siraVar = false;            // gidilecek kazazede var
  int siraKazazede = -1;           // sıradaki kazazede
  Sebep sebep = Sebep::Sensor;     // neden gidilecek
  Renk siraRenk = Renk::Belirsiz;  // sıradaki kazazedenin rengi
  bool baskaSor = false;           // "başka kazazede var mı?" sorulacak
  int bilgiKazazede = -1;          // bilgileri sorulacak kazazede; -1 = yok
};

class Canta {
 public:
  explicit Canta(int kitNo);

  // Bileklikten gelen mesaj; simdiMs mesajın geldiği an. Döner: mesaj işlendi mi.
  bool mesajAl(const uint8_t m[], int uzunluk, uint32_t simdiMs);

  // Saniyede bir: kazazedelerin kaydını günceller.
  void saniye(uint32_t simdiMs);

  // Personelin tabletteki dokunuşları.
  void yasSec(int kazazede, Yas yas);
  void olayDokun(int kazazede, Oyku o);  // işaretli değilse işaretler, işaretliyse kaldırır
  void bakildi(int kazazede, uint32_t simdiMs);  // "Baktım"
  void baskaYok(uint32_t simdiMs);  // "Başka kazazede yok"
  void bulDokun(int kazazede, uint32_t simdiMs);  // "Bul": aranmıyorsa başlar, aranıyorsa biter

  // Düğmesine basılan bileklik, bir kez verilir; -1 = basılmadı.
  int dugmeAl();

  // Gönderilecek mesajlar. Döner: mesajın uzunluğu; gönderilecek mesaj yoksa 0.
  // m en az kMesajEnFazlaBayt yer almalı.
  int yanipSonMesajiHazirla(uint32_t simdiMs, uint8_t m[]) const;  // sıradakinin bilekliğine
  int bulMesajiHazirla(uint32_t simdiMs, uint8_t m[]) const;  // aranan bilekliğe
  // Bu kazazedenin bilekliğine, saniyede bir. Bileklik kullanımda değilse 0.
  int durumMesajiHazirla(int kazazede, uint32_t simdiMs, uint8_t m[]) const;

  // Kalıcı bellek (kayit.h): program açılınca, ilk mesajdan önce bir kez yukle(), sonra
  // dakikada bir kaydet(). Döner: başarılı mı. "Başka kazazede yok" cevabı saklanmaz.
  bool kaydet(uint32_t simdiMs, const char* dosya) const {
    return kitKaydet(kit_, kKitBoyu, kitNo_, simdiMs, dosya);
  }
  bool yukle(uint32_t simdiMs, const char* dosya);

  // Biten olayı arşive yazar. Bilgiler (alerji, hastalık...) yazılmaz: kişisel sağlık bilgisi.
  bool arsivle(uint32_t simdiMs, const char* dosya) const {
    return kitKaydet(kit_, kKitBoyu, kitNo_, simdiMs, dosya, false);
  }

  // Yeni olay: kit boşalır. Önce arsivle() ile eski olay arşive yazılmalı.
  void yeniOlay();

  EkranBilgisi ekranBilgisi(uint32_t simdiMs) const;
  // Bir kazazedenin anlık değerleri: bilekliğe ve tabletin ekranına aynı değerler gider.
  Degerler degerler(int kazazede, uint32_t simdiMs) const;
  const Kazazede* kit() const { return kit_; }
  Bilgi& bilgi(int kazazede) { return kit_[kazazede].bilgi; }  // tabletin ekranı değiştirir
  void bilgiErtele(int kazazede);  // "Sonra sor": sıra ötekilere geçer
  int kitNo() const { return kitNo_; }
  int aranan(uint32_t simdiMs) const;  // "Bul" ile aranan kazazede; -1 = yok
  // Bilekliğe mesaj ulaşabiliyor mu: ondan haber geliyor mu (takılı olması gerekmez)?
  bool ulasilir(int kazazede, uint32_t simdiMs) const;

 private:
  int kullanilan(uint32_t simdiMs) const;  // kullanımdaki bileklik sayısı
  bool siradaki(uint32_t simdiMs, SiraOgesi& o) const;

  int kitNo_;
  Kazazede kit_[kKitBoyu];
  int bakilanAdet_ = 0;     // "başka yok" denildiğinde kullanımdaki bileklik sayısı
  int dugme_ = -1;          // düğmesine basılan bileklik; -1 = yok
  int aranan_ = -1;         // "Bul" ile aranan kazazede; -1 = yok
  uint32_t bulMs_ = 0;      // "Bul"a basıldığı an
  int bilgiKazazede_ = -1;  // bilgileri sorulan kazazede; -1 = yok

  // Yeniden açılış: kayıt yüklendi, ilk dakika henüz bitmedi.
  bool acilisBekleniyor_ = false;
  uint32_t yuklemeMs_ = 0;
};
