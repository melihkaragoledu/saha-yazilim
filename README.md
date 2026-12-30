# TRİYAJ-360 — Saha yazılımı

C++17 ile yazılmış, donanımdan bağımsız bir kütüphane, onu bilgisayarda çalıştıran bir simülatör ve cihazların (bileklikler, merkez) yazılımı.

Kütüphane (`lib/`) sensörü kendisi okumaz, ekrana çizmez, ağ kullanmaz. Yalnız karar verir ve ne gösterileceğini söyler. Bu yüzden aynı kod bilgisayarda, ESP32 kartlarında ve Raspberry Pi'de derlenir. Cihazların kodu (`donanim/`) kütüphaneyi parçalara bağlar.

## Cihazlar

| Cihaz | Ne yapar |
| --- | --- |
| Kazazede bilekliği | Bilekten nabzı ölçer; merkezin verdiği rengi gösterir. |
| Personel bilekliği | Personele sıradaki kazazedeyi ve ziyaretin sorularını gösterir, titreşir, QR gösterir. |
| Parmak cihazı | Parmaktan oksijeni ölçer. Hangi cihaz olacağı henüz seçilmedi. |
| Merkez (Raspberry Pi) | Wi-Fi ağını kurar; rengi hesaplar, sırayı tutar, kaydı yazar; tabloyu, grafikleri, QR'ı ve eski olayları gösterir. |

Renk iki değerden çıkar: nabız ve oksijen.

| Durum | Renk |
| --- | --- |
| İkisi de normal | Yeşil |
| Biri normal dışı | Sarı |
| Biri normal, öteki ölçülemiyor | Sarı, ekranda "ölçülemedi" yazar |
| Biri kritik | Kırmızı |
| Nabız yok | Kırmızı; 15 dakika sürerse mor (yaşam belirtisi alınamadı) |
| İkisi de ölçülemiyor | Belirsiz |

Değer değişince renk beklemeden değişir. Sınırlar ve kaynakları `lib/triyaj/triyaj.h` dosyasında.

Herkese bakıldıktan sonra, ATT gelene kadar merkezin ekranında konuşabilen kazazedelere kısa sorular sorulur: alerji, hastalık, ilaç, şikâyet, hamilelik, son yemek. Cevaplar düğmeyle seçilir; tabloda, kazazedenin sayfasında ve QR'da görünür. Rengi etkilemez, olay bitince silinir (`lib/akis/bilgi.h`).

## Klasörler

| Klasör | İçindekiler |
| --- | --- |
| `lib/triyaj/` | Karar motoru: ölçülen değerlere bakıp rengi verir. |
| `lib/akis/` | Ziyaret akışı ve dakika kaydı (`akis`), sıradaki kazazedenin seçimi (`sira`), kazazedenin söylediği bilgiler: alerji, hastalık, ilaç... (`bilgi`). |
| `lib/sensor/` | Sensör okumalarını güvenilir değere çevirir: bilek ve parmak cihazı; emin değilse "bilinmiyor" der. Ham sinyal işleme: nabız (`ppg`). |
| `lib/kayit/` | Kalıcı kayıt (bütün kiti tek dosyaya yazma ve geri okuma) ve QR metinleri. |
| `lib/haber/` | Cihazlar arası mesajlar (`mesaj`) ve merkezin mesajları işlemesi (`canta`). |
| `lib/kol/` | Personel bilekliğinin ekran sayfaları, düğmeleri ve QR resmi. Ekranı kendisi çizmez. |
| `lib/desen/` | Titreşim ve ışık desenlerinin zamanlaması. |
| `lib/qr/` | Hazır QR kütüphanesi ([Project Nayuki](https://www.nayuki.io/page/qr-code-generator-library), MIT lisansı). Projede bizim yazmadığımız tek kütüphane kodu. |
| `donanim/` | Cihazların yazılımı: bileklikler (ESP32, PlatformIO), merkez (Raspberry Pi, SDL2). Parçalar, bağlantılar ve kurulum `donanim/README.md` dosyasında. |
| `sim/` | Simülatör ve ekran önizlemesi. Yalnız bilgisayarda çalışır, karta yüklenmez. |
| `ornekler/` | Programların ürettiği örnek çıktılar: QR sayfası, ekran önizlemesi, cihazların ekran resimleri. |

Kodda eski adlar geçer: merkez `canta` ("çanta ünitesi"), personel bilekliği `kol` ("kol ünitesi").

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
g++ -std=c++17 -Wall -Wextra -Ilib/triyaj -Ilib/sensor -Ilib/akis -Ilib/kayit -Ilib/haber -Ilib/kol -Ilib/qr -Ilib/desen -Isim lib/triyaj/triyaj.cpp lib/sensor/bileklik.cpp lib/akis/akis.cpp lib/akis/sira.cpp lib/akis/bilgi.cpp lib/kayit/kayit.cpp lib/haber/mesaj.cpp lib/haber/canta.cpp lib/kol/kol.cpp lib/qr/qrcodegen.c lib/desen/desen.cpp sim/sanal.cpp sim/simulasyon.cpp sim/senaryolar.cpp sim/main.cpp -o simulator.exe
```

Ekran önizlemesi:

```
g++ -std=c++17 -Wall -Wextra -Ilib/triyaj -Ilib/sensor -Ilib/akis -Ilib/haber -Ilib/kol -Ilib/qr -Ilib/desen lib/kol/kol.cpp lib/qr/qrcodegen.c lib/desen/desen.cpp lib/haber/mesaj.cpp sim/onizleme.cpp -o onizleme.exe
```

Cihazlar: bileklikler PlatformIO ile derlenip yüklenir; merkez Raspberry Pi'nin üstünde `donanim/merkez/derle.sh` ile derlenir (`donanim/README.md`, `donanim/merkez/KURULUM.md`).

## Çalıştırma

```
./simulator.exe deprem 1
./simulator.exe deprem 1 qr.html
./onizleme.exe ekran.html
./onizleme.exe ekran.html 320 240
```

- **simulator:** İlk sözcük senaryo (`deprem`, `okul`, `kalabalik` ya da `oncelik`), ikincisi tohum. Aynı tohum hep aynı sonucu verir. Üçüncü sözcük verilirse QR'lar o HTML dosyasına da çizilir.
- **onizleme:** Personel bilekliğinin bütün ekran sayfalarını bir HTML dosyasına çizer. Ekran varsayılan olarak 480 × 320 piksel; başka bir boy için eni ve boyu yazılır.

`ornekler/qr_ornek.html` ve `ornekler/ekran_onizleme.html` bu komutlarla üretildi (`deprem 1` ve varsayılan ekran boyu).

## Durum

- **Hazır:** Kütüphane, simülatör ve ekran önizlemesi bilgisayarda çalışıyor. Cihazların yazılımı yazıldı: bileklikler ESP32 için derlendi, merkez Linux'ta derlendi; hepsi bilgisayarda sahte parçalarla denendi. Merkezin programı Raspberry Pi 4'te ve 7" ekranında örnek verilerle çalıştırıldı.
- **Henüz yok:** Bilekliklerle gerçek deneme. Parmak cihazının bağlantısı; bağlanana kadar oksijen "ölçülemedi" görünür ve kimse yeşil olmaz. Sensörlerin sınırları gerçek sinyalle ayarlanacak.
