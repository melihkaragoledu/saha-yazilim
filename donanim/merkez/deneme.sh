# Merkezin deneme modunu Raspberry Pi'de derler ve açar (açıklama: deneme.cpp).
# Kullanım, proje klasöründe: sh donanim/merkez/deneme.sh
# Açık olan merkez programını kapatır; Pi yeniden açılınca merkez yine kendiliğinden gelir.
set -e
P="$(cd "$(dirname "$0")/../.." && pwd)"
M="$P/donanim/merkez"
L="$P/lib"

echo "Derleniyor, bir iki dakika sürebilir..."
gcc -c -O2 "$L/qr/qrcodegen.c" -o "$M/deneme_qr.o"
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$M" -I"$P/donanim/ortak" -I"$P/sim" -I"$L/triyaj" -I"$L/sensor" -I"$L/akis" \
  -I"$L/kayit" -I"$L/haber" -I"$L/kol" -I"$L/qr" -I"$L/desen" $(sdl2-config --cflags) \
  "$M/deneme.cpp" "$M/ekran.cpp" \
  "$P/sim/sanal.cpp" "$P/sim/simulasyon.cpp" "$P/sim/senaryolar.cpp" \
  "$L/triyaj/triyaj.cpp" "$L/sensor/bileklik.cpp" "$L/sensor/kanul.cpp" \
  "$L/akis/akis.cpp" "$L/akis/sira.cpp" "$L/kayit/kayit.cpp" "$L/haber/mesaj.cpp" \
  "$L/haber/canta.cpp" "$L/kol/kol.cpp" "$L/desen/desen.cpp" "$M/deneme_qr.o" \
  $(sdl2-config --libs) -lSDL2_ttf -o "$M/deneme"
rm "$M/deneme_qr.o"
echo "Derlendi: $M/deneme"

pkill -x merkez || true  # kaydını yazıp kapanır
# Uzaktan (ssh ile) çalıştırılınca da Pi'nin kendi ekranında açılır.
export DISPLAY="${DISPLAY:-:0}"
"$M/deneme"
