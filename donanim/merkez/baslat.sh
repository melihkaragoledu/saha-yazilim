# Merkezin programını başlatır. Program çökerse 2 saniye sonra yeniden açılır; ESC ile
# kapatılırsa açılmaz. Masaüstü açılınca kendiliğinden çalışır (KURULUM.md, 5. adım).
cd "$(dirname "$0")"
while true; do
  if ./merkez; then
    break
  fi
  sleep 2
done
