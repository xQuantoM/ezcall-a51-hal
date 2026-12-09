#!/system/bin/sh
SCRIPT_DIR=${0%/*}
MOD=/data/adb/modules/ezcall-hal-patch

install_one() {
  src="$1"
  rel="$2"
  ctx="$3"
  [ -f "$src" ] || return 0
  dst_mod="$MOD/$rel"
  dst_sys="/$rel"
  mount -o remount,rw,bind "$dst_sys" 2>/dev/null || true
  cp "$src" "$dst_mod" && echo "UPDATED $rel"
  chmod 0644 "$dst_mod"
  chcon "$ctx" "$dst_mod"
  mount -o remount,ro,bind "$dst_sys" 2>/dev/null || true
}

HPID=$(pidof android.hardware.audio.service | awk '{print $1}')
echo "old HAL pid=$HPID"
[ -n "$HPID" ] && kill -9 "$HPID" 2>/dev/null
sleep 1

install_one /data/local/tmp/libaudioproxy_new.so "vendor/lib/libaudioproxy.so" "u:object_r:vendor_file:s0"
install_one /data/local/tmp/audiohal_new.so "vendor/lib/hw/audio.primary.exynos9611.so" "u:object_r:vendor_file:s0"
install_one /data/local/tmp/audio_policy_new.xml "vendor/etc/audio_policy_configuration.xml" "u:object_r:vendor_configs_file:s0"
install_one /data/local/tmp/mixer_paths_new.xml "vendor/etc/mixer_paths.xml" "u:object_r:vendor_configs_file:s0"
install_one /data/local/tmp/mixer_paths_ti_new.xml "vendor/etc/mixer_paths_ti.xml" "u:object_r:vendor_configs_file:s0"

sleep 4
echo "new HAL pid=$(pidof android.hardware.audio.service)"
setprop ctl.restart audioserver
sleep 3
sh "$SCRIPT_DIR/checkhal4.sh"
sh "$SCRIPT_DIR/killtest2.sh"
echo DEPLOY_ALL_DONE
