# Merkezin programını Raspberry Pi'de derler (bkz. KURULUM.md).
# Kullanım, proje klasöründe: sh donanim/merkez/derle.sh
# Çıktı: donanim/merkez/merkez
set -e
P="$(cd "$(dirname "$0")/../.." && pwd)"
M="$P/donanim/merkez"
L="$P/lib"

gcc -c -O2 "$L/qr/qrcodegen.c" -o "$M/qrcodegen.o"
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$M" -I"$P/donanim/ortak" -I"$L/triyaj" -I"$L/sensor" -I"$L/akis" -I"$L/kayit" \
  -I"$L/haber" -I"$L/kol" -I"$L/qr" -I"$L/desen" $(sdl2-config --cflags) \
  "$M/main.cpp" "$M/merkez.cpp" "$M/ekran.cpp" "$M/udp.cpp" \
  "$L/triyaj/triyaj.cpp" "$L/sensor/bileklik.cpp" "$L/sensor/kanul.cpp" "$L/sensor/maske.cpp" \
  "$L/akis/akis.cpp" "$L/akis/sira.cpp" "$L/kayit/kayit.cpp" "$L/haber/mesaj.cpp" \
  "$L/haber/canta.cpp" "$L/kol/kol.cpp" "$L/desen/desen.cpp" "$M/qrcodegen.o" \
  $(sdl2-config --libs) -lSDL2_ttf -o "$M/merkez"
rm "$M/qrcodegen.o"
echo "Derlendi: $M/merkez"
