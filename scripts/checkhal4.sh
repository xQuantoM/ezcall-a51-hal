#!/system/bin/sh
HPID=$(pidof android.hardware.audio.service | awk '{print $1}')
[ -z "$HPID" ] && HPID=$(pgrep -f "android.hardware.audio.service" | head -1)
echo "HALPID=$HPID"
if [ -z "$HPID" ]; then
  echo "ERROR: android.hardware.audio.service not running"
  exit 1
fi
echo "exynos9611 maps: $(grep -c exynos9611 /proc/$HPID/maps 2>/dev/null)"
echo "default maps: $(grep -c "audio.primary.default" /proc/$HPID/maps 2>/dev/null)"
grep "audio.primary" /proc/$HPID/maps 2>/dev/null | head -8
echo "== cmdline =="
cat /proc/$HPID/cmdline 2>/dev/null | tr '\0' ' '; echo
