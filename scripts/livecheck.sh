#!/system/bin/sh
TINYMIX=$(command -v tinymix 2>/dev/null || echo /data/local/tmp/tinymix)
if [ ! -x "$TINYMIX" ]; then
  echo "ERROR: tinymix not found in PATH or /data/local/tmp/tinymix"
  exit 1
fi
for c in "ABOX NSRC0" "ABOX NSRC1" "ABOX NSRC2" "ABOX SPUS OUT1" "ABOX SIFS2" "ABOX UAIF3 SPK" "ABOX UAIF0 SPK" "ABOX UAIF4 SPK" "ABOX Audio Mode" "ABOX Sound Type"; do
  echo "--- $c"
  "$TINYMIX" "$c" 2>&1
done
echo "== D1p / D9c / D10c status =="
for p in pcm1p pcm9c pcm10c; do
  echo "--- $p"
  cat /proc/asound/card0/$p/sub0/status 2>&1
done
HPID=$(pidof android.hardware.audio.service | awk '{print $1}')
echo "== HAL ($HPID) snd fds =="
[ -n "$HPID" ] && ls -l "/proc/$HPID/fd" 2>/dev/null | grep snd
