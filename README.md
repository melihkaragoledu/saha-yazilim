# Saha yazılımı

C++17 ile yazılmış, donanımdan bağımsız bir kütüphane ve onu bilgisayarda çalıştıran bir simülatör.

Kütüphane (`lib/`) sensörü kendisi okumaz, ekrana çizmez, telsiz kullanmaz. Yalnız karar verir ve ne gösterileceğini söyler. Bu yüzden hem bilgisayarda hem ESP32 kartında derlenecek biçimde yazıldı. Kartta henüz denenmedi.

## Klasörler

| Klasör | İçindekiler |
| --- | --- |
| `lib/triyaj/` | Karar motoru: ölçülen değerlere bakıp sonucu verir. |
| `lib/akis/` | Ziyaret akışı ve dakika kaydı (`akis`), sıradaki işin seçimi (`sira`). |
| `lib/sensor/` | Sensör okumalarını güvenilir değere çevirir: bileklik, solunum sensörü, göz maskesi. Emin değilse "bilinmiyor" der. |
| `lib/kayit/` | Kalıcı kayıt (bütün kiti tek dosyaya yazma ve geri okuma) ve QR metinleri. |
| `lib/haber/` | Cihazlar arası mesajlar (`mesaj`) ve merkez ünite (`canta`). |
| `lib/kol/` | Kol ünitesinin ekran sayfaları, düğmeleri ve QR resmi. Ekranı kendisi çizmez. |
| `lib/desen/` | Titreşim ve ışık desenlerinin zamanlaması. |
| `lib/qr/` | Hazır QR kütüphanesi ([Project Nayuki](https://www.nayuki.io/page/qr-code-generator-library), MIT lisansı). Projede bizim yazmadığımız tek kod. |
| `sim/` | Simülatör ve ekran önizlemesi. Yalnız bilgisayarda çalışır, karta yüklenmez. |
| `ornekler/` | Programların ürettiği örnek çıktılar. Tarayıcıda açılır. |

Her parçanın `.h` dosyası ne yaptığını, `.cpp` dosyası nasıl yaptığını anlatır. Okumaya `.h` dosyalarından başlayın.

## Kod kuralları

- C++17, yalnız standart kütüphane.
- `lib/` içinde dinamik bellek yok: `new`, `std::vector`, `std::string` kullanılmaz.
- `lib/` donanım bilmez. Zaman (milisaniye) ve okumalar fonksiyonlara dışarıdan verilir.
- Zor C++ yapılarından kaçınıldı; kod sade tutuldu.

## Derleme

Gereken: C++17 destekleyen bir g++ (Windows'ta MinGW). Komutlar reponun ana klasöründe çalıştırılır.

Simülatör:

```
g++ -std=c++17 -Wall -Wextra -Ilib/triyaj -Ilib/sensor -Ilib/akis -Ilib/kayit -Ilib/haber -Ilib/kol -Ilib/qr -Ilib/desen -Isim lib/triyaj/triyaj.cpp lib/sensor/bileklik.cpp lib/sensor/kanul.cpp lib/sensor/maske.cpp lib/akis/akis.cpp lib/akis/sira.cpp lib/kayit/kayit.cpp lib/haber/mesaj.cpp lib/haber/canta.cpp lib/kol/kol.cpp lib/qr/qrcodegen.c lib/desen/desen.cpp sim/sanal.cpp sim/simulasyon.cpp sim/senaryolar.cpp sim/main.cpp -o simulator.exe
```

Ekran önizlemesi:

```
g++ -std=c++17 -Wall -Wextra -Ilib/triyaj -Ilib/sensor -Ilib/akis -Ilib/haber -Ilib/kol -Ilib/qr -Ilib/desen lib/kol/kol.cpp lib/qr/qrcodegen.c lib/desen/desen.cpp lib/haber/mesaj.cpp sim/onizleme.cpp -o onizleme.exe
```

## Çalıştırma

```
./simulator.exe deprem 1
./simulator.exe deprem 1 qr.html
./onizleme.exe ekran.html
./onizleme.exe ekran.html 320 240
```

- **simulator:** İlk sözcük senaryo (`deprem`, `okul` ya da `kalabalik`), ikincisi tohum. Aynı tohum hep aynı sonucu verir. Üçüncü sözcük verilirse QR'lar o HTML dosyasına da çizilir.
- **onizleme:** Kol ünitesinin bütün ekran sayfalarını bir HTML dosyasına çizer. Ekran varsayılan olarak 480 × 320 piksel; başka bir boy için eni ve boyu yazılır.

`ornekler/` klasöründeki iki dosya bu komutlarla üretildi (`deprem 1` ve varsayılan ekran boyu).

## Durum

- **Hazır:** Kütüphane, simülatör ve ekran önizlemesi bilgisayarda çalışıyor.
- **Henüz yok:** ESP32 ana programları (telsizle gönderme, ekrana çizme, dakikada bir kalıcı belleğe yazma) ve sensör, ekran, titreşim motoru sürücüleri. Donanım seçilince yazılacak.
