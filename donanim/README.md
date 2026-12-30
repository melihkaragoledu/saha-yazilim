# Donanım: cihazlar, görevleri ve bağlantıları

Bu klasör, `lib/` altındaki kodu elektronik malzeme listesindeki (9 Aralık 2026) parçalara
bağlayan kodu içerir. Hangi cihazın ne iş yaptığı ve hangi parçanın hangi pine bağlandığı
burada yazılı. Listede yazmayan konularda seçim yazılım tarafından yapıldı; bunlar
"Proje kararı" diye işaretli.

## Cihazlar

Bir kitte üç çeşit cihaz var. Hepsi merkezin (Raspberry Pi) kurduğu Wi-Fi ağına bağlanır;
birbirleriyle değil, yalnız merkezle konuşur.

| Cihaz | Adet | Parçalar (listeden) | Ne yapar |
|---|---|---|---|
| Kazazede bilekliği | kazazede başına 1 (en çok 10) | XIAO ESP32S3, MAX30102, 1,3" ekran, 8'li LED şerit, titreşim motoru, düğme, pil | Bilekten nabzı ölçer, merkeze gönderir. Merkezden gelen rengi ekranda ve LED'lerde gösterir. Düğmesine basılınca ziyaret başlar. |
| Parmak cihazı | kazazede başına 1 | henüz seçilmedi | Parmaktan oksijeni ölçer. |
| Personel bilekliği | 1 | Kazazede bilekliğinin aynısı, sensörsüz (nabız sensörü takılmaz) | Eski tasarımdaki "kol ünitesi": personele sıradaki kazazedeyi söyler ("H-03'e git"), ziyaretin ekranlarını gösterir, titreşir, ATT için QR gösterir. |
| Merkez | 1 | Raspberry Pi 4, 7" dokunmatik ekran, powerbank | Kitin Wi-Fi ağını kurar. Eski tasarımdaki "çanta ünitesi"nin işini yapar: rengi hesaplar, sırayı tutar, kaydı SD karta yazar. Ekranda kazazede tablosunu, grafikleri ve QR'ı gösterir. |

Hangi kod nerede çalışır:

| Kod (`lib/`) | Kazazede bilekliği | Personel bilekliği | Merkez |
|---|---|---|---|
| `triyaj` (renk kuralı) | | | ✓ |
| `sensor` (nabız ve oksijen kararları) | ham sinyal işleme (`ppg`) | | ✓ |
| `akis`, `kayit` (ziyaret, sıra, kayıt, QR metni) | | | ✓ |
| `haber` (mesajlar) | ✓ | ✓ | ✓ |
| `kol` (personelin ekranları), `qr` | | ✓ | ✓ (QR) |
| `desen` (titreşim ve ışık zamanlaması) | ✓ | ✓ | |

## Proje kararları (malzeme listesinden farklı olanlar)

- **Personel bilekliği için listeye bir bileklik seti daha eklenmeli.** Listede personelin
  ekranı yok; eski tasarımda bu iş "kol ünitesi"nindi. Bileklik setinde ekran, titreşim
  motoru ve düğme olduğu için aynı set kullanılır. Nabız sensörü gerekmez.
- **Rengi merkez hesaplar** (listede: bileklik). Renk için yaş grubu (personelden) ve iki
  cihazın değeri birlikte gerekiyor; ikisi de merkezde. Renk tek yerde
  hesaplanınca bileklik, kayıt ve ATT'nin özeti hep aynı rengi gösterir. Bileklik rengi
  saniyede bir merkezden alır. Elektronik ekibi uygun buldu (11 Aralık).
- **Göz modülü projeden çıktı** (19 Aralık kararı). Renkte onun yerini oksijen aldı.
- **Kanül ve maske projeden çıktı** (26 Aralık kararı): nefes ölçülmez; ADS1115, termistör
  ve jak gerekmez.
- **Parmak cihazı** (26 Aralık kararı; hangi cihaz olacağı açık): oksijen parmaktan, nabız
  bilekten. Cihaz merkeze oksijeni, nabzı ve takılı olup olmadığını "Parmak" mesajıyla
  göndermeli (`lib/haber/mesaj.h`, `parmakMesaji`). Bağlanana kadar oksijen "ölçülemedi"
  görünür ve kimse yeşil olmaz. Bilekliğin MAX30102'si oksijeni de hesaplar ama renge
  girmez. Parmağa da bir MAX30102 kabloyla bağlanırsa ikisinin adresi aynı olur (0x57):
  ikincisi XIAO'nun ikinci I²C hattına bağlanır, koda eklenir.
- **QR personel bilekliğinde ve merkez ekranında gösterilir** (listede: kazazede bilekliğinde).
  Bu, 10 Aralık 2026 kararı. Personel bilekliğinin ekranı küçük (1,3"); telefon okuyamazsa
  merkezin 7" ekranındaki QR kullanılır.
- **Personel bilekliğinde tek düğme:** kısa basınca sıradaki seçenek seçilir, uzun basınca
  seçilen düğmeye basılmış olur. Yeni parça gerekmez. Sahada zor gelirse bilekliğe iki
  düğme daha eklenebilir.
- **Kıpırdama:** listede ivmeölçer yok. Bileklik kıpırdamayı nabız sinyalinin bozulmasından
  anlar (bkz. `lib/sensor/ppg.h`).

## Haberleşme

- Merkez kendi Wi-Fi ağını kurar (internet gerekmez). Ağın adı `TRIYAJ-` ve kit numarası
  (ör. `TRIYAJ-007`). Merkezin adresi sabit: `10.42.0.1`.
- Mesajlar `lib/haber/mesaj.h`'deki biçimde, UDP ile, 4210 numaralı kapıdan gider.
- Cihazlar mesajlarını merkezin adresine gönderir. Merkez cihazlara giden mesajları ağdaki
  herkese gönderir (yayın); her cihaz yalnız kendi kitinin ve kendi numarasının mesajını alır.
  Mesajlar saniyede bir yinelendiği için kaybolan mesajın yerini sonraki alır.
- QR isteğinin cevabı (QR metninin parçaları) yalnız isteyen cihaza gider. Wi-Fi tek
  cihaza gönderilen mesajın ulaştığını denetler, ulaşmazsa yeniden gönderir; QR parçaları
  saniyede bir yinelenmediği için kaybolmamalı.

## Klasörler

| Klasör | İçinde |
|---|---|
| `bileklik/` | Kazazede bilekliğinin yazılımı (`main.cpp`) |
| `personel/` | Personel bilekliğinin yazılımı (`main.cpp`): kol ünitesinin (`lib/kol`) sayfalarını çizer |
| `merkez/` | Merkezin programı (Raspberry Pi): Wi-Fi (`udp`), gelen ve giden mesajlar (`merkez`), ekran (`ekran`), `main.cpp`; Pi'de derleme (`derle.sh`), bileklik olmadan deneme modu (`deneme.cpp`, `deneme.sh`), başlatma (`baslat.sh`), kurulum notu (`KURULUM.md`) |
| `ortak/` | Cihazların ortak kodu: Wi-Fi (`ag`), bilekliklerin ekranı, LED'leri, düğmesi, motoru ve pili (`bileklik_donanimi`), yüklemeden önce değiştirilen ayarlar (`ayar.h`) |
| `platformio.ini` | Hangi cihaz hangi kartla ve hangi kütüphanelerle derlenir |

Kütüphaneler (PlatformIO kendisi indirir): SparkFun MAX3010x (nabız sensörü), Adafruit
ST7789 ve GFX (ekran), U8g2_for_Adafruit_GFX (ekranda
Türkçe harfler), Adafruit NeoPixel (LED şerit). Merkez SDL2 ve SDL2_ttf kullanır (ekran,
dokunma, yazı); Pi'ye `apt` ile kurulur (`merkez/KURULUM.md`).

## Bilekliklerin ekranı

Kazazede bilekliği: üstte bilekliğin numarası (H01) ve rengi, altında merkezin hesapladığı
nabız ve oksijen, takılı olmayan cihaz, pil ve "Ziyarette". Merkezden
5 saniye renk gelmezse renk yazılmaz, LED'ler söner. Sıradaki kazazede bu bileklikse LED'ler
saniyede bir yanıp söner.

Personel bilekliği: üstte başlık (zemin, sayfanın kazazedesinin rengi), altında 3 satır,
en altta 2 × 2 seçenek. Tek düğmeyle kullanılır:
- **Kısa basış:** sıradaki seçenek seçilir; seçili seçenek beyazdır.
- **Uzun basış (en az 0,8 saniye):** seçili seçenek yapılır, motor kısa titrer.
- Sayfa değişince seçim ilk seçeneğe döner. Seçenekler son 1 saniyede değiştiyse uzun basış
  yok sayılır: personel eski sayfadaki bir seçeneğe basmak istemiş olabilir.
- QR sayfasında QR ekranın üstünü kaplar; altta QR'ın başlığı ve köşeli ayraç içinde seçili
  seçenek yazar. Bir QR karesi 2 piksel (yaklaşık 0,2 mm): telefon okuyamazsa merkezin
  ekranındaki QR kullanılır.
- Personel bilekliğinin LED'leri kullanılmaz (takılmasa da olur).

Yazı sığmazsa küçülür; en küçük harfle de sığmazsa iki satıra bölünür.

Örnek ekranlar (yazılım bilgisayarda sahte donanımla çalıştırılıp çizildi; 2 kat büyük):
`ornekler/kazazede_bilekligi_ekranlari.png`, `ornekler/personel_bilekligi_ekranlari.png`.

## Merkezin ekranı

Merkezin 7" ekranındaki sayfalar (`merkez/ekran.h`):
- **Tablo:** Solda renklere göre kazazede sayısı ve personelin gideceği kazazede (tabloda
  satırı da beyaz çerçeveli). Biri kötüleştiyse ya da ona hiç bakılmadıysa kutu onun
  renginde, başlığı "ÖNCELİKLİ KAZAZEDE". Yalnız sensörü çıktıysa koyu, başlığı "SIRADAKİ
  KONTROL"; kırmızılara bakıldığı da yazar. Şu an gidilecek kimse yoksa "BEKLEYEN
  KAZAZEDE YOK" ve sensörlerin izlediği yazar. Altında personelin şu an kimin yanında olduğu. Sağda
  kullanımdaki her bileklik bir satır: numarası ve rengi, nabız, oksijen, bilgi. Ölçülemeyen değerin
  yerinde turuncu "ölçülemedi" yazar. Son sütunda
  ("Takip") personel gerekmiyorsa "Cihazlar izliyor", gerekiyorsa turuncu yazıyla sebebi
  ("Nabzı durdu"); altında son bakıştan beri geçen süre. Sensör sorunu varsa değerin altında
  turuncu yazar (parmak cihazınınki oksijenin altında, ör. "Parmak cihazı takılamadı"). Sağ üstte "Yeni olay" düğmesi.
  Normal dışı değer sarı, kritik değer kırmızı kutudadır: rengi hangi değerin değiştirdiği
  görünür. Kutu, satırın rengiyle aynı anda değişir.
- **Kazazede:** Bir satıra dokununca açılır. Üstte rengin sebebi (ör. "Kritik: nabız"), olay
  ve sensörlerin durumu. Nabız ve oksijen birer satır: solda değer ve durumu (normal,
  yüksek, düşük, kritik; `lib/triyaj`'daki kuralla), sağda son 30 dakikanın grafiği (dakika
  kayıtlarından). Grafiğin zemini yaş grubunun sınırlarıyla boyalı: yeşil normal, sarı
  normal değil, kırmızı kritik. Her nokta bir dakikanın ortalaması, büyük nokta son değer;
  değer olmayan dakikada çizgi kopar, ölçek değerlere göre genişler. Grafiklerin altındaki
  şerit her dakikanın triyaj rengidir.
  Altta yaş grubu, son bakış, nabzın durup durmadığı, "Bilgiler" ve QR düğmeleri. Alerji
  varsa üstte turuncu yazar.
- **Bilgiler:** Bakılacak kimse kalmayınca tablonun solunda mavi "SIRADA: BİLGİ AL" kutusu
  çıkar; dokununca o kazazedenin soruları açılır (kazazedenin sayfasındaki "Bilgiler"
  düğmesiyle de). Önce "Konuşabiliyor mu?", sonra her sayfada bir soru, sonda özet: "Düzelt",
  "Hepsini sil" (onay ister), "Kaydet". Seçilen düğme mavi ve işaretli olur, yeniden basınca
  kalkar. Sorarken çağrı çıkarsa üstte turuncu "ÖNCE BURAYA GİT" yazar; dokununca tablo
  açılır, girilenler kalır. Tablonun "Bilgi" sütununda durumu, alerji varsa "ALERJİ" yazar.
- **QR:** Kazazedenin sayfasındaki "ATT için QR" ya da tablodaki "Olay özeti" düğmesiyle
  açılır. QR'ın metni personel bilekliğindekiyle aynı (`lib/kayit`), bilgiler daha uzun; dakikada bir yenilenir.
- **Yeni olay:** "Emin misiniz?" diye sorar, olaydaki kazazede sayısını yazar. "Evet, yeni
  olay başlat" eski olayı merkezde arşive yazar (`olay_001.bin`, `olay_002.bin`...) ve
  tabloyu boşaltır. Alerji, hastalık gibi bilgiler arşive yazılmaz, silinir. Arşiv yazılamazsa hiçbir şey silinmez, sayfada yazar. Bileklikler
  kazazedelerden çıkarılmış olmalı. "Vazgeç" tabloya döner. Düğmeler birbirinden uzak:
  yanlışlıkla iki kez dokunmak yeni olay başlatmaz.
- **Çıkış:** "Yeni olay" sayfasının üstündeki düğme. "Evet, programı kapat" denince
  masaüstü gelir; takip durur, kayıtlar silinmez.
- **Eski olaylar:** "Yeni olay" sayfasının sağ altındaki düğmeyle açılır. Arşivdeki olaylar,
  en yeni önce: numarası, kazazede sayısı, kaydın süresi ve renkler (pilli saat olmadığı için
  tarih yok). Birine dokununca o olayın tablosu, satıra dokununca o kazazedenin bütün olay
  boyunca grafikleri açılır. Yalnız bakılır: dosyalar ve süren olay değişmez. QR'ı yoktur.
- **Gizlilik:** 5 dakika dokunulmazsa ekran tabloya döner (personel bilekliğindeki QR da
  5 dakikada kapanır).

Ekran saniyede bir ve dokununca yeniden çizilir. Ekrandaki renk ve değerler bilekliklere
gidenlerle aynıdır.

Örnek ekranlar (ekran bilgisayardaki Linux'ta gerçek SDL2 ile çizildi; 35
dakikalık örnek bir olay): `ornekler/merkez_ekranlari.png`.

## Derleme ve yükleme

Merkezin programı PlatformIO ile değil, Raspberry Pi'nin kendisinde derlenir:
`merkez/KURULUM.md`. Aşağıdaki adımlar ESP32 cihazları için.

1. Bilgisayara PlatformIO kurulur (VS Code eklentisi ya da `pip install platformio`).
   İlk derlemede ESP32 araçlarını kendisi indirir; diskte 5-6 GB yer tutar. İki bilekliğin
   yazılımı da 26 Aralık 2026'da hatasız derlendi.
2. `ortak/ayar.h` açılır: kit numarası, bilekliğin numarası (`kKazazedeNo`: 0 = H01 ...
   9 = H10) ve Wi-Fi şifresi yazılır. Her bileklik farklı numarayla yüklenir.
3. Bileklik USB ile bağlanır, `donanim` klasöründe:
   `pio run -e bileklik -t upload` (kazazede bilekliği) ya da
   `pio run -e personel -t upload` (personel bilekliği).
4. Ölçümleri görmek için: `pio device monitor`. Bileklik saniyede bir nabzı, sinyal
   kalitesini, temas durumunu, son saniyedeki kızılötesi ışığın ortalamasını ("ışık"),
   kıpırdama durumunu, ağa bağlı olup olmadığını yazar. Nabız sensörü bulunamazsa
   açılışta yazar.

Donanımda ayarlanacaklar (bilgisayarda gerçek sinyal yok):
- `lib/sensor/ppg.h` → `temasAlt`: sensör deriye değmiyorken ve değerken seri ekrandaki
  "ışık" değeri izlenir, ikisinin arasına konur.

## Bağlantılar

### Kazazede bilekliği ve personel bilekliği (XIAO ESP32S3)

| XIAO pini | GPIO | Bağlanan |
|---|---|---|
| D0 | 1 | Pil gerilimi: pil + → 100K → D0 → 100K → GND |
| D1 | 2 | Ekran DC |
| D2 | 3 | Ekran CS |
| D3 | 4 | Ekran RST |
| D4 | 5 | I²C SDA: MAX30102 |
| D5 | 6 | I²C SCL: MAX30102 |
| D6 | 43 | LED şerit veri (DIN) |
| D7 | 44 | Düğme (öbür ucu GND; iç direnç kullanılır) |
| D8 | 7 | Ekran SCL (SPI saat) |
| D9 | 8 | Titreşim motoru: 1K → 2N2222 tabanı; motor 3V3 ile transistör arasında, uçlarında 1N4148 |
| D10 | 9 | Ekran SDA (SPI veri) |

- Ekranın BLK (arka ışık) ucu 3V3'e bağlanır.
- MAX30102'nin adresi 0x57; I²C 3,3 V seviyesinde (listedeki not).
- D6 açılışta birkaç milisaniye veri yazar; LED'ler açılışta bir an yanıp sönebilir, zararsız.

### Merkez (Raspberry Pi 4)

- Ekran HDMI ile bağlı, dokunmatiği USB ile; yatay kullanılır (1024 × 600).
- Wi-Fi ağı, derleme ve programın açılışta başlaması: `merkez/KURULUM.md`.
