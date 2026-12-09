#!/system/bin/sh
APK=$(pm path app.ezcall.android | head -1 | sed 's/package://')
echo "APK=$APK"
if [ -z "$APK" ]; then
  echo "ERROR: app.ezcall.android is not installed"
  exit 1
fi
export XCALL_AUDIO_TOKEN=$(printf '%064d' 0)
export CLASSPATH=$APK
rm -f /data/local/tmp/ez.log
setsid app_process /system/bin --nice-name=ezcall_audio app.ezcall.android.CallAudioServer 45678 </dev/null >/data/local/tmp/ez.log 2>&1 &
SPID=$!
sleep 4
cat /data/local/tmp/ez.log
kill -9 "$SPID" 2>/dev/null
for p in $(pidof ezcall_audio 2>/dev/null); do kill -9 "$p" 2>/dev/null; done
echo TEST_DONE
