# Merkezin programını başlatır. Program çökerse 2 saniye sonra yeniden açılır; ESC ya da
# "Çıkış" ile kapatılırsa açılmaz. Masaüstü açılınca kendiliğinden çalışır (KURULUM.md, 5.
# adım); masaüstündeki TRİYAJ-360 simgesi de bunu çalıştırır (simge.sh).
cd "$(dirname "$0")"
# Program zaten açıksa ikincisi başlamaz (simgeye iki kez dokunulursa).
exec 9> /tmp/triyaj-merkez.kilit
flock -n 9 || exit 0
while true; do
  if ./merkez; then
    break
  fi
  sleep 2
done
