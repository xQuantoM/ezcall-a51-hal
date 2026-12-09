#!/system/bin/sh
SCRIPT_DIR=${0%/*}
for p in $(pidof ezcall_audio 2>/dev/null); do kill -9 "$p" 2>/dev/null; echo "killed $p"; done
sleep 1
sh "$SCRIPT_DIR/test_intercept2.sh"
echo "== D1p/D9c idle states =="
cat /proc/asound/card0/pcm1p/sub0/status /proc/asound/card0/pcm9c/sub0/status 2>&1
