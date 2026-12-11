// Cihaza yüklemeden önce değiştirilen ayarlar (bütün ESP32 cihazlarında aynı dosya).

#pragma once

// Kitin numarası. Merkezdeki numarayla aynı olmalı; Wi-Fi ağının adı buradan gelir
// (7 → TRIYAJ-007).
constexpr int kKitNo = 7;

// Bu bilekliğin numarası (yalnız kazazede bilekliğinde kullanılır): 0 = H01, 1 = H02, ...
// 9 = H10. Her bilekliğe yüklemeden önce değiştirilir; numara bilekliğin üstüne de yazılır.
constexpr int kKazazedeNo = 0;

// Merkezin Wi-Fi ağının şifresi (en az 8 harf). Merkezin kurulum notundaki şifreyle aynı.
constexpr char kAgSifresi[] = "triyaj360";
