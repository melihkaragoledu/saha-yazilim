# Merkezin kurulumu (Raspberry Pi 4)

Merkez kitin Wi-Fi ağını kurar, cihazlardan gelen ölçümleri alır, rengi ve sırayı hesaplar,
kaydı tutar ve 7" ekranda kazazede tablosunu gösterir. Bu not Pi'yi sıfırdan hazırlar.

**Durum (18 Aralık 2026):** Program Raspberry Pi 4'te 1. ve 2. adımla derlendi, yatay ekranla
açıldı, dokunmatik çalıştı. 5. adım denendi: Pi yeniden açılınca program kendiliğinden geldi.
3. adım (Wi-Fi ağı) ve gerçek bileklikler henüz denenmedi.

Gerekenler: Raspberry Pi 4, 7" dokunmatik HDMI ekran (1024 × 600), HDMI – micro HDMI kablosu,
dokunmatik için ekranın USB kablosu, Raspberry Pi OS (masaüstlü, 64 bit) yazılmış USB bellek
ya da SD kart, kurulum sırasında internet (kablo ya da Wi-Fi).

## 1. Paketler

Terminalde:

```
sudo apt update
sudo apt install g++ libsdl2-dev libsdl2-ttf-dev fonts-dejavu-core
```

SDL2 ekrana çizer ve dokunmayı okur; SDL2_ttf yazıları çizer; DejaVu yazı tipinde Türkçe
harfler var.

## 2. Proje ve derleme

Proje klasörü Pi'deki ev klasörüne `triyaj-yazilim` adıyla kopyalanır (USB bellek ya da
`git clone`). Sonra:

```
cd ~/triyaj-yazilim
sh donanim/merkez/derle.sh
```

Kit numarası cihazlarla aynı dosyadan gelir: `donanim/ortak/ayar.h` (`kKitNo`). Numara
değişirse yeniden derlenir.

## 3. Wi-Fi ağı

Ağın adı `TRIYAJ-` ve kit numarası (7 → `TRIYAJ-007`), şifresi `ayar.h`'deki `kAgSifresi`:

```
sudo nmcli device wifi hotspot ifname wlan0 con-name TRIYAJ ssid TRIYAJ-007 band bg password triyaj360
sudo nmcli connection modify TRIYAJ connection.autoconnect yes connection.autoconnect-priority 100
```

- `band bg`: 2,4 GHz. Bileklikler (ESP32) 5 GHz ağa bağlanamaz.
- Bu ağ kurulunca Pi'nin adresi kendiliğinden `10.42.0.1` olur; cihazlar bu adrese gönderir.
- Pi bu ağı kurarken Wi-Fi'dan internete çıkamaz. Kurulumdan sonra internet gerekmez;
  güncelleme gerekirse kablo takılır.

Denemek için: telefonla `TRIYAJ-007` ağına bağlanılır.

## 4. Ekran

Ekran yatay kullanılır (1024 × 600); yön ayarı gerekmez. Ekranın HDMI kablosu Pi'nin güç
girişine yakın olan micro HDMI girişine (HDMI 0), dokunmatiğin USB kablosu Pi'nin bir USB
girişine takılır. Program başka boyda bir ekranda da çalışır; görüntü ekrana sığdırılır.

İlk deneme: `cd ~/triyaj-yazilim/donanim/merkez && ./merkez`. ESC ile ya da ekrandan kapanır:
"Yeni olay" → "Çıkış" → "Evet, programı kapat".

## 5. Açılışta kendiliğinden başlasın

```
mkdir -p ~/.config/autostart
cat > ~/.config/autostart/triyaj-merkez.desktop <<SON
[Desktop Entry]
Type=Application
Name=TRİYAJ-360 merkez
Exec=sh $HOME/triyaj-yazilim/donanim/merkez/baslat.sh
SON
```

Pi yeniden açılınca masaüstüyle birlikte program da açılır. `baslat.sh` program çökerse onu
yeniden başlatır.

**Masaüstü simgesi:** Çıkıştan sonra programı yeniden açmak için. Bir kez çalıştırılır:

```
sh ~/triyaj-yazilim/donanim/merkez/simge.sh
```

Simgeye çift dokunulur. Pi ne yapılacağını sorarsa "Çalıştır" (Execute) seçilir.

## 6. Deneme modu (bileklik olmadan)

```
sh ~/triyaj-yazilim/donanim/merkez/deneme.sh
```

Açık olan merkez programı kapanır, ekrana 10 sanal kazazede gelir (simülatörün öncelik
senaryosu; tablo boş başlar, ATT 25. dakikada gelir). **Değerler gerçek ölçüm değildir:** her sayfada ve QR'da
"DENEME · ÖRNEK VERİ" yazar. Wi-Fi ağı gerekmez, `kit.bin` kaydı değişmez.

- "DENEME · ÖRNEK VERİ" yazısının altında örnek olay başlayalı geçen süre yazar. Yazıya
  dokununca (ya da sağ ok tuşuyla) 1 dakika ileri gider. Arada biri kötüleşirse ya da sensörü
  çıkarsa tam o anda durur; "ÖNCELİKLİ KAZAZEDE" kutusu kaçırılmaz. Sonra yeniden dokunun.
- "Yeni olay" → "Evet": deneme baştan başlar.
- ESC ile ya da "Yeni olay" → "Çıkış" ile kapanır. Pi yeniden açılınca normal program yine kendiliğinden gelir.

## Kayıt

- Kazazedelerin kaydı dakikada bir `donanim/merkez/kit.bin` dosyasına yazılır. Program
  kapanıp açılınca (elektrik kesilince de) buradan geri okunur.
- Pi'nin pilli saati yok: kapalıyken geçen süre bilinmez. Geri okunan kayıtta son bakışın
  zamanı, kaydın yazıldığı ana göre hesaplanır.
- **Eski olaylar:** "Yeni olay" sayfasının sağ altındaki "Eski olaylar" düğmesiyle arşivdeki
  olaylara ekrandan bakılır.
- **Yeni olay:** Tablonun sağ üstündeki "Yeni olay" düğmesi "Emin misiniz?" diye sorar.
  "Evet, yeni olay başlat" denince eski olay aynı klasöre arşivlenir (`olay_001.bin`,
  `olay_002.bin`...), tablo boşalır. Arşiv dosyaları silinmez; gerekirse bir USB belleğe
  kopyalanır. Arşiv yazılamazsa (ör. SD kart dolu) hiçbir şey silinmez, ekranda yazar.
- Kayıt dosyasının biçimi 19 Aralık 2026'da değişti (göz modülü çıktı): eski biçimdeki
  `kit.bin` açılmaz, kit boş başlar.

## Sorun olursa

| Ne oluyor | Ne yapılır |
|---|---|
| "4210 numaralı kapı açılamadı" | Program zaten açık. Pi yeniden başlatılır. |
| "Yazı tipi açılamadı" | 1. adımdaki `fonts-dejavu-core` kurulur. |
| Bileklikler ağa bağlanmıyor | Ağın adı ve şifresi `ayar.h`'dekiyle aynı mı? Ağ 2,4 GHz mi (`band bg`)? |
| Ekrana dokununca bir şey olmuyor | Ekranın USB kablosu (4. adım) denetlenir. |
