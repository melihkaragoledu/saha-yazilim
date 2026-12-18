# Donanım: cihazlar, görevleri ve bağlantıları

Bu klasör, `lib/` altındaki kodu elektronik malzeme listesindeki (9 Aralık 2026) parçalara
bağlayan kodu içerir. Hangi cihazın ne iş yaptığı ve hangi parçanın hangi pine bağlandığı
burada yazılı. Listede yazmayan konularda seçim yazılım tarafından yapıldı; bunlar
"Proje kararı" diye işaretli.

## Cihazlar

Bir kitte dört çeşit cihaz var. Hepsi merkezin (Raspberry Pi) kurduğu Wi-Fi ağına bağlanır;
birbirleriyle değil, yalnız merkezle konuşur.

| Cihaz | Adet | Parçalar (listeden) | Ne yapar |
|---|---|---|---|
| Kazazede bilekliği | kazazede başına 1 (en çok 10) | XIAO ESP32S3, MAX30102, ADS1115 + iki NTC termistörlü kanül (burun ve ağız), 1,3" ekran, 8'li LED şerit, titreşim motoru, düğme, pil | Nabız, oksijen ve nefesi ölçer, merkeze gönderir. Merkezden gelen rengi ekranda ve LED'lerde gösterir. Düğmesine basılınca ziyaret başlar. |
| Personel bilekliği | 1 | Kazazede bilekliğinin aynısı, sensörsüz (nabız sensörü, ADS1115 ve kanül jakı takılmaz) | Eski tasarımdaki "kol ünitesi": personele sıradaki kazazedeyi söyler ("H-03'e git"), ziyaretin ekranlarını gösterir, titreşir, ATT için QR gösterir. |
| Göz modülü | kazazede başına 1 (en çok 10) | ESP32-CAM, 2 kızılötesi LED, beyaz LED, düğme, pil; gözlüğe takılı | Merkez isteyince (kırmızıda 5, yeşilde 15 dakikada bir) göz bebeğinin ışığa tepkisini kendiliğinden ölçer, sonucu merkeze gönderir. Düğmesine basınca da ölçer. |
| Merkez | 1 | Raspberry Pi 4, 7" dokunmatik ekran, powerbank | Kitin Wi-Fi ağını kurar. Eski tasarımdaki "çanta ünitesi"nin işini yapar: rengi hesaplar, sırayı tutar, kaydı SD karta yazar. Ekranda kazazede tablosunu, grafikleri ve QR'ı gösterir. |

Hangi kod nerede çalışır:

| Kod (`lib/`) | Kazazede bilekliği | Personel bilekliği | Göz modülü | Merkez |
|---|---|---|---|---|
| `triyaj` (renk kuralı) | | | | ✓ |
| `sensor` (nabız, nefes ve göz kararları) | ham sinyal işleme (`ppg`, `ntc`) | | göz bebeği (`gozbebegi`) | ✓ |
| `akis`, `kayit` (ziyaret, sıra, kayıt, QR metni) | | | | ✓ |
| `haber` (mesajlar) | ✓ | ✓ | ✓ | ✓ |
| `kol` (personelin ekranları), `qr` | | ✓ | | ✓ (QR) |
| `desen` (titreşim ve ışık zamanlaması) | ✓ | ✓ | | |

## Proje kararları (malzeme listesinden farklı olanlar)

- **Personel bilekliği için listeye bir bileklik seti daha eklenmeli.** Listede personelin
  ekranı yok; eski tasarımda bu iş "kol ünitesi"nindi. Bileklik setinde ekran, titreşim
  motoru ve düğme olduğu için aynı set kullanılır. Nabız sensörü, ADS1115 ve jak gerekmez.
- **Rengi merkez hesaplar** (listede: bileklik). Renk için göz tepkisi (göz modülünden),
  yaş grubu (personelden) ve renk titremesi önlemi (son 30 saniye) gerekiyor; bunların hepsi
  merkezde. Renk tek yerde hesaplanınca bileklik, kayıt ve ATT'nin özeti hep aynı rengi
  gösterir. Bileklik rengi saniyede bir merkezden alır. Elektronik ekibi uygun buldu (11 Aralık).
- **Göz modülü sonucu doğrudan merkeze gönderir** (listede: bilekliğe). Bütün cihazlar zaten
  merkezin ağında (bkz. `lib/haber/mesaj.h`). Elektronik ekibi uygun buldu (11 Aralık).
- **Her kazazedeye ayrı göz modülü** (listede: 1 tane; 19 Aralık kararı). Modül bileklikle
  aynı numarayı taşır, ATT gelene kadar takılı kalır; göz de otomatik ölçülmüş olur.
- **QR personel bilekliğinde ve merkez ekranında gösterilir** (listede: kazazede bilekliğinde).
  Bu, 10 Aralık 2026 kararı. Personel bilekliğinin ekranı küçük (1,3"); telefon okuyamazsa
  merkezin 7" ekranındaki QR kullanılır.
- **Personel bilekliğinde tek düğme:** kısa basınca sıradaki seçenek seçilir, uzun basınca
  seçilen düğmeye basılmış olur. Yeni parça gerekmez. Sahada zor gelirse bilekliğe iki
  düğme daha eklenebilir.
- **Kanülün jakı üç uçlu olmalı** (öneri; elektronik ekibi kesinleştirir): iki termistör ve ortak GND,
  ör. 3,5 mm stereo jak.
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
| `goz/` | Göz modülünün yazılımı (`main.cpp`): kamerayı ve LED'leri sürer, ölçümü `lib/sensor/gozbebegi` yapar |
| `merkez/` | Merkezin programı (Raspberry Pi): Wi-Fi (`udp`), gelen ve giden mesajlar (`merkez`), ekran (`ekran`), `main.cpp`; Pi'de derleme (`derle.sh`), bileklik olmadan deneme modu (`deneme.cpp`, `deneme.sh`), başlatma (`baslat.sh`), kurulum notu (`KURULUM.md`) |
| `ortak/` | Cihazların ortak kodu: Wi-Fi (`ag`), bilekliklerin ekranı, LED'leri, düğmesi, motoru ve pili (`bileklik_donanimi`), yüklemeden önce değiştirilen ayarlar (`ayar.h`) |
| `platformio.ini` | Hangi cihaz hangi kartla ve hangi kütüphanelerle derlenir |

Kütüphaneler (PlatformIO kendisi indirir): SparkFun MAX3010x (nabız sensörü), Adafruit
ADS1X15 (termistörün gerilimi), Adafruit ST7789 ve GFX (ekran), U8g2_for_Adafruit_GFX (ekranda
Türkçe harfler), Adafruit NeoPixel (LED şerit). Göz modülünün kamera kütüphanesi
(esp32-camera) Arduino altyapısının içinde gelir. Merkez SDL2 ve SDL2_ttf kullanır (ekran,
dokunma, yazı); Pi'ye `apt` ile kurulur (`merkez/KURULUM.md`).

## Bilekliklerin ekranı

Kazazede bilekliği: üstte bilekliğin numarası (H01) ve rengi, altında merkezin hesapladığı
nabız, oksijen ve nefes, eksik sensör ("Kanül takılı değil"), pil ve "Ziyarette". Merkezden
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

## Göz modülü

Modül gözlüğe takılıdır. Personel gözlüğü ilk ziyarette bileklikle birlikte takar; gözlük
ATT gelene kadar takılı kalır. Ölçme zamanını merkez seçer ve modüle "ölç" mesajı gönderir:
kırmızıda ve belirsizde 5, sarıda ve yeşilde 15 dakikada bir; nefes ya da nabız durunca ve
renk kötüleşince hemen. Ölçüm yaklaşık 2,5 saniye sürer; bu sırada gözlük oynatılmamalı:

1. Kızılötesi LED'ler yanar (göz kızılötesini görmez, göz bebeği değişmez). Yarım saniye
   kamera ışığa alışır.
2. 1 saniye ışıksız resim çekilir: göz bebeğinin ilk çapı.
3. Beyaz LED yanar, 1 saniye daha resim çekilir: göz bebeği küçülür.
4. Sonuç merkeze gider. Ziyaret sürüyorsa personel bilekliği kendiliğinden sonraki sayfaya
   geçer.

Kartın kırmızı LED'i: ölçüm sürerken yanar, sonuç gidince söner. Ölçülemediyse (göz
kapalı, modül kaydı, göz bebeği bulunamadı) ya da ağ yoksa 2 saniye hızlı yanıp söner.
Beklerken ağ yoksa yavaş yanıp söner.

Ölçülemezse modül merkeze "ölçemedim" der; merkez 15 saniye sonra yeniden ister. 1 dakika
ölçülemezse personeli çağırır ("Gözü ölçülemedi, gözlüğüne bak"): personel göz kapağını elle
açar, gözlüğü düzeltir. Gözü kapalı kazazedede modülün kendiliğinden ölçüp ölçemeyeceği
gerçek cihazla denenmedi.

Karar (ayrıntı ve kaynaklar `lib/sensor/gozbebegi.h`'de). Sağlıklı yetişkinde göz bebeği
ışıkta ortalama %35 küçülür, küçülme ortalama 0,23 saniyede başlar, ortalama hız saniyede
2,74 mm'dir (470 kişi; [Rattan ve ark., 2024](https://doi.org/10.4103/IJO.IJO_953_23)).
Modül ışıktan önceki çapa ve ışıktan 0,8 saniye sonraki çapa bakar:

| Sonuç | Ne zaman | Renk için |
|---|---|---|
| Yok | %5'ten az küçüldü (bundan azı kameranın ölçüm payında; proje kararı) | kritik; nefes ve nabız da yoksa mor |
| Zayıf | saniyede 0,8 mm'den yavaş küçüldü ([Shoyombo ve ark., 2018](https://www.nature.com/articles/s41598-018-25477-7): anormal) | kritik |
| Gecikmeli | saniyede 1,4 mm'den yavaş (sağlıklıların ortalamasının iki standart sapma altı) | anormal |
| Normal | daha hızlı | normal |

Modülün yapımı için öneriler (elektronik tarafıyla kesinleşecek):
- **Işık geçirmez lastik:** Gözlükte kameranın çevresinde göze oturan, ışık geçirmeyen bir
  lastik (ör. dürbün ya da kamera vizörü lastiği). Ortam ışığı göz bebeğini önceden
  küçültür, küçülme azalır; lastik bunu ve kameranın gözden uzaklaşmasını önler.
- **Kameranın odağı:** Gözün durduğu uzaklığa (yaklaşık 3 cm) ayarlanır; OV2640'ın merceği
  biraz çevrilerek yapılır.
- **LED'ler yandan:** Kızılötesi ve beyaz LED'ler kameranın hemen yanına değil, biraz
  uzağına konur. Işık kameranın tam yanından gelirse göz bebeği parlak görünebilir
  (fotoğraftaki kırmızı göz); yöntem göz bebeğini koyu bekler.
- **Beyaz LED:** muayene feneri kadar parlak yeter (ör. 5 mm beyaz LED).

## Merkezin ekranı

Merkezin 7" ekranındaki sayfalar (`merkez/ekran.h`):
- **Tablo:** Solda renklere göre kazazede sayısı ve personelin gideceği kazazede (tabloda
  satırı da beyaz çerçeveli). Biri kötüleştiyse ya da ona hiç bakılmadıysa kutu onun
  renginde, başlığı "İLK GİDİLECEK". Yalnız kontrol gerekiyorsa (sensörü çıktı, gözü ölçülemedi) koyu, başlığı "SIRADAKİ
  KONTROL"; kırmızılara bakıldığı da yazar. Şu an gidilecek kimse yoksa
  sıradaki göz ölçümünü hangi modülün, kaç dakika sonra yapacağı yazar ("otomatik"). Altında
  personelin şu an kimin yanında olduğu. Sağda kullanımdaki her bileklik bir satır: numarası
  ve rengi, nabız, oksijen, nefes, göz tepkisi. Son sütunda beyaz yazı modülün kendiliğinden
  ölçeceği zaman ("Göz · 3 dk sonra"), turuncu yazı personelin gideceği sebeptir ("Nefesi
  durdu", "Göz ölçülemedi"); altında son bakıştan beri geçen süre. Sensör sorunu varsa satırın altında
  turuncu yazar (ör. "Bileklik yerinde değil"). Sağ üstte "Yeni olay" düğmesi.
- **Kazazede:** Bir satıra dokununca açılır. Üstte rengin sebebi (ör. "Kritik: nabız"), öykü
  ve sensörlerin durumu. Nabız, nefes ve oksijen birer satır: solda değer ve durumu (normal,
  yüksek, düşük, kritik; `lib/triyaj`'daki kuralla), sağda son 30 dakikanın grafiği (dakika
  kayıtlarından). Grafikte gölgeli bant yaş grubunun normal aralığı, kesik kırmızı çizgiler
  kritik sınırlardır; ölçek değerlere göre genişler, değer olmayan dakikada çizgi kopar.
  Altta göz tepkisi, yaş grubu, son bakış ve QR düğmesi.
- **QR:** Kazazedenin sayfasındaki "ATT için QR" ya da tablodaki "Olay özeti" düğmesiyle
  açılır. QR'ın metni personel bilekliğindekiyle aynı (`lib/kayit`); dakikada bir yenilenir.
- **Yeni olay:** "Emin misiniz?" diye sorar, olaydaki kazazede sayısını yazar. "Evet, yeni
  olay başlat" eski olayı merkezde arşive yazar (`olay_001.bin`, `olay_002.bin`...) ve
  tabloyu boşaltır. Arşiv yazılamazsa hiçbir şey silinmez, sayfada yazar. Bileklikler
  kazazedelerden çıkarılmış olmalı. "Vazgeç" tabloya döner. Düğmeler birbirinden uzak:
  yanlışlıkla iki kez dokunmak yeni olay başlatmaz.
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
   İlk derlemede ESP32 araçlarını kendisi indirir; diskte 5-6 GB yer tutar. Üç cihazın
   yazılımı da 11 Aralık 2026'da hatasız ve uyarısız derlendi.
2. `ortak/ayar.h` açılır: kit numarası, bilekliğin numarası (`kKazazedeNo`: 0 = H01 ...
   9 = H10) ve Wi-Fi şifresi yazılır. Her bileklik farklı numarayla yüklenir. Göz modülü de
   aynı kazazedenin bilekliğiyle aynı numarayla yüklenir.
3. Bileklik USB ile bağlanır, `donanim` klasöründe:
   `pio run -e bileklik -t upload` (kazazede bilekliği) ya da
   `pio run -e personel -t upload` (personel bilekliği).
   Göz modülü CP2102 ile bağlanır, GPIO 0 GND'ye bağlıyken kart açılır:
   `pio run -e goz -t upload`. Sonra GPIO 0 ayrılır, kart yeniden açılır.
4. Ölçümleri görmek için: `pio device monitor`. Bileklik saniyede bir nabzı, sinyal
   kalitesini, temas durumunu, son saniyedeki kızılötesi ışığın ortalamasını ("ışık"),
   kıpırdama durumunu, kanüldeki iki termistörün (burun, ağız) takılı olup olmadığını ve
   sıcaklığını, ağa bağlı olup olmadığını yazar. Nabız sensörü ya da ADS1115 bulunamazsa
   açılışta yazar.

Donanımda ayarlanacaklar (bilgisayarda gerçek sinyal yok):
- `lib/sensor/ppg.h` → `temasAlt`: sensör deriye değmiyorken ve değerken seri ekrandaki
  "ışık" değeri izlenir, ikisinin arasına konur.
- `lib/sensor/ntc.h` → `enAzSalinim`: kanül takılıyken nefes yokkenki sıcaklık oynaması
  izlenir; bu değer ondan büyük kalmalı.
- İki termistör mankende birlikte denenir: merkezdeki nefes hızı verilen nefes sayısıyla aynı
  olmalı, iki katı değil. Burun ve ağız aynı nefesi 0,6 saniyeden daha arayla görürse nefes
  iki kez sayılır; o zaman `lib/sensor/kanul.h` → `enKisaAralikMs` büyütülür.
- Göz modülü, `goz/main.cpp`:
  - `kPikselMm`: modül bir cetvele, gözün duracağı yere tutulur; seri ekrandan değil,
    çekilen resimden 1 mm'nin kaç piksel olduğu sayılır. Yanlışsa hız yanlış çıkar.
  - `kPozlama`, `kKazanc`: seri ekranda her ölçümde "fark" yazar (göz bebeği resmin
    ortalamasından ne kadar koyu). En az 60 olmalı; göz bebeği koyu, iris gri, deri açık
    görünecek şekilde ayarlanır.
  - Mankenin mekanik irisiyle denenir: tepki yok, yavaş ve hızlı.

## Bağlantılar

### Kazazede bilekliği ve personel bilekliği (XIAO ESP32S3)

| XIAO pini | GPIO | Bağlanan |
|---|---|---|
| D0 | 1 | Pil gerilimi: pil + → 100K → D0 → 100K → GND |
| D1 | 2 | Ekran DC |
| D2 | 3 | Ekran CS |
| D3 | 4 | Ekran RST |
| D4 | 5 | I²C SDA: MAX30102 ve ADS1115 |
| D5 | 6 | I²C SCL: MAX30102 ve ADS1115 |
| D6 | 43 | LED şerit veri (DIN) |
| D7 | 44 | Düğme (öbür ucu GND; iç direnç kullanılır) |
| D8 | 7 | Ekran SCL (SPI saat) |
| D9 | 8 | Titreşim motoru: 1K → 2N2222 tabanı; motor 3V3 ile transistör arasında, uçlarında 1N4148 |
| D10 | 9 | Ekran SDA (SPI veri) |

- Ekranın BLK (arka ışık) ucu 3V3'e bağlanır.
- ADS1115: ADDR ucu GND'ye (adres 0x48). Burundaki termistör A0'a, ağızdaki A1'e; ikisi de
  aynı biçimde: 3V3 → 10K → A0 (A1) → termistör → GND. A0 ve A1 ile GND arasına birer
  100 nF. Termistör takılı değilken girişi 3,3 V'a çıkar; iki giriş de 3,3 V'taysa bileklik
  "kanül takılı değil" der.
- MAX30102'nin adresi 0x57; I²C 3,3 V seviyesinde (listedeki not).
- D6 açılışta birkaç milisaniye veri yazar; LED'ler açılışta bir an yanıp sönebilir, zararsız.

### Göz modülü (ESP32-CAM, AI-Thinker)

| GPIO | Bağlanan |
|---|---|
| 12 | Beyaz LED: 1K → 2N2222 tabanı (açılışta düşük kalır, LED yanmaz) |
| 13 | Düğme (öbür ucu GND; iç direnç kullanılır) |
| 14 | Kızılötesi LED'ler: 1K → 2N2222 tabanı |
| 33 | Kartın üstündeki kırmızı LED: ölçüm sürüyor / sonuç gitti (kodda) |

- SD kart kullanılmaz; GPIO 4'teki kartın kendi flaş LED'i kodda hep kapalı tutulur.
- Yazılım yüklemek için CP2102: U0R, U0T, GND; yüklerken GPIO 0 GND'ye.

### Merkez (Raspberry Pi 4)

- Ekran HDMI ile bağlı, dokunmatiği USB ile; yatay kullanılır (1024 × 600).
- Wi-Fi ağı, derleme ve programın açılışta başlaması: `merkez/KURULUM.md`.
