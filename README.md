# TRİYAJ-360 — Saha yazılımı

C++17 ile yazılmış, donanımdan bağımsız bir kütüphane, onu bilgisayarda çalıştıran bir simülatör ve cihazların (bileklik, merkez) yazılımı.

Kütüphane (`lib/`) sensörü kendisi okumaz, ekrana çizmez, ağ kullanmaz. Yalnız karar verir ve ne gösterileceğini söyler. Bu yüzden aynı kod bilgisayarda, ESP32 kartlarında ve Raspberry Pi'de derlenir. Cihazların kodu (`donanim/`) kütüphaneyi parçalara bağlar.

## Cihazlar

| Cihaz | Ne yapar |
| --- | --- |
| Kazazede bilekliği | Bilekten nabzı ölçer (yedek); merkezin verdiği rengi ekranda ve LED'lerde gösterir. |
| Parmak cihazı | Parmaktan nabzı ve oksijeni ölçer (MAX30102). Bilekliğe kabloyla bağlıdır. |
| Merkez (tablet: Raspberry Pi, 7" dokunmatik ekran) | Wi-Fi ağını kurar; rengi hesaplar, sırayı tutar, kaydı yazar. Personel kazazedeye bu ekrandan bakar; tablo, grafikler, QR, fiş ve eski olaylar da buradadır. |

Renk iki değerden çıkar: nabız ve oksijen. Nabızda öncelik parmağın; parmak ölçemezse bileğin nabzı kullanılır.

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

Personelin tablette yaptıkları:

- **Bakış:** Yaş grubunu seçer, gördüyse olayı işaretler, "Baktım"a basar.
- **Bul:** O kazazedenin bilekliğinin ışığı en çok 2 dakika yanıp söner.
- **Yazdır:** Kazazedenin değerlerini, grafiklerini ve QR'ını küçük bir kâğıda sığacak biçimde hazırlar. Yazıcı henüz bağlı değil; şimdilik yalnız önizlemesi görünür.

## Klasörler

| Klasör | İçindekiler |
| --- | --- |
| `lib/triyaj/` | Karar motoru: ölçülen değerlere bakıp rengi verir. |
| `lib/akis/` | Personelin bakışı ve dakika kaydı (`akis`), sıradaki kazazedenin seçimi (`sira`), kazazedenin söylediği bilgiler: alerji, hastalık, ilaç... (`bilgi`). |
| `lib/sensor/` | Sensör okumalarını güvenilir değere çevirir: bilek ve parmak cihazı; emin değilse "bilinmiyor" der. Ham sinyal işleme: nabız (`ppg`). |
| `lib/kayit/` | Kalıcı kayıt (bütün kiti tek dosyaya yazma ve geri okuma) ve QR metinleri. |
| `lib/haber/` | Cihazlar arası mesajlar (`mesaj`) ve merkezin mesajları işlemesi (`canta`). |
| `lib/desen/` | Titreşim ve ışık desenlerinin zamanlaması. |
| `lib/qr/` | QR resmi (`qr`) ve hazır QR kütüphanesi (`qrcodegen`, [Project Nayuki](https://www.nayuki.io/page/qr-code-generator-library), MIT lisansı). `qrcodegen` projede bizim yazmadığımız tek kütüphane kodu. |
| `donanim/` | Cihazların yazılımı: bileklik (ESP32, PlatformIO), merkez (Raspberry Pi, SDL2). Parçalar, bağlantılar ve kurulum `donanim/README.md` dosyasında. |
| `sim/` | Simülatör. Yalnız bilgisayarda çalışır, karta yüklenmez. |
| `ornekler/` | Programların ürettiği örnek çıktılar: QR sayfası ve cihazların ekran resimleri. |

Kodda eski bir ad geçer: merkez `canta` ("çanta ünitesi").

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
g++ -std=c++17 -Wall -Wextra -Ilib/triyaj -Ilib/sensor -Ilib/akis -Ilib/kayit -Ilib/haber -Ilib/qr -Isim lib/triyaj/triyaj.cpp lib/sensor/bileklik.cpp lib/akis/akis.cpp lib/akis/sira.cpp lib/akis/bilgi.cpp lib/kayit/kayit.cpp lib/haber/mesaj.cpp lib/haber/canta.cpp lib/qr/qr.cpp lib/qr/qrcodegen.c sim/sanal.cpp sim/simulasyon.cpp sim/senaryolar.cpp sim/main.cpp -o simulator.exe
```

Cihazlar: bileklik PlatformIO ile derlenip yüklenir; merkez Raspberry Pi'nin üstünde `donanim/merkez/derle.sh` ile derlenir (`donanim/README.md`, `donanim/merkez/KURULUM.md`).

## Çalıştırma

```
./simulator.exe deprem 1
./simulator.exe deprem 1 qr.html
```

- **simulator:** İlk sözcük senaryo (`deprem`, `okul`, `kalabalik` ya da `oncelik`), ikincisi tohum. Aynı tohum hep aynı sonucu verir. Üçüncü sözcük verilirse QR'lar o HTML dosyasına da çizilir.

`ornekler/qr_ornek.html` bu komutla üretildi (`deprem 1`).

## Durum

- **Hazır:** Kütüphane ve simülatör bilgisayarda çalışıyor. Cihazların yazılımı yazıldı: bileklik ESP32 için, merkez Linux'ta derlendi; ikisi de bilgisayarda sahte parçalarla denendi. Merkezin önceki sürümü Raspberry Pi 4'te ve 7" ekranında örnek verilerle çalıştırıldı.
- **Henüz yok:** Bileklikle ve sensörlerle gerçek deneme. Yazıcının bağlantısı. Sensörlerin sınırları gerçek sinyalle ayarlanacak.
