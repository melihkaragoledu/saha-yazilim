# Masaüstüne TRİYAJ-360 simgesi koyar: "Çıkış"tan sonra program buradan yeniden açılır.
# Bir kez çalıştırılır: sh donanim/merkez/simge.sh
set -e
M="$(cd "$(dirname "$0")" && pwd)"
D="$(xdg-user-dir DESKTOP 2>/dev/null || echo "$HOME/Desktop")"
mkdir -p "$D"
cat > "$D/triyaj-merkez.desktop" <<SON
[Desktop Entry]
Type=Application
Name=TRİYAJ-360
Icon=utilities-system-monitor
Exec=sh "$M/baslat.sh"
Terminal=false
SON
chmod +x "$D/triyaj-merkez.desktop"
echo "Simge kondu: $D/triyaj-merkez.desktop"
