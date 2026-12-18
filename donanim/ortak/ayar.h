// Cihaza yüklemeden önce değiştirilen ayarlar (bütün ESP32 cihazlarında aynı dosya).

#pragma once

// Kitin numarası. Merkezdeki numarayla aynı olmalı; Wi-Fi ağının adı buradan gelir
// (7 → TRIYAJ-007).
constexpr int kKitNo = 7;

// Kazazede bilekliğinin ve göz modülünün numarası: 0 = H01, 1 = H02, ... 9 = H10. Her
// cihaza yüklemeden önce değiştirilir; numara cihazın üstüne de yazılır. Bir kazazedenin
// bilekliği ile göz modülünün numarası aynı olmalı.
constexpr int kKazazedeNo = 0;

// Merkezin Wi-Fi ağının şifresi (en az 8 harf). Merkezin kurulum notundaki şifreyle aynı.
constexpr char kAgSifresi[] = "triyaj360";
