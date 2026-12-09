#!/usr/bin/env python3
"""Package EZCALL a51/vendor/ into release/ezcall-hal-patch.zip (Magisk module)."""
import pathlib
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
VENDOR = ROOT / "vendor"
OUT = ROOT / "release" / "ezcall-hal-patch.zip"

MODULE_PROP = """id=ezcall-hal-patch
name=EzCall PSTN Call Audio HAL Patch
version=1.2
versionCode=3
author=local
description=PSTN call-audio interception for EzCall on a51: patched audio.primary + libaudioproxy (Telephony TX/RX), audio policy and mixer paths.
"""

CUSTOMIZE_SH = """# Only install the /system/bin/su forwarding shim if no real su exists at
# /system/bin/su or /system/xbin/su (prevents shadowing Magisk installs that
# place real su directly at /system/bin/su, while still allowing upgrades
# from v1.0/v1.1 shims).
if [ -e /system/bin/su ] && ! grep -qE '(# ezcall-su-shim|/product/bin/su)' /system/bin/su 2>/dev/null; then
  ui_print "- Existing /system/bin/su detected; skipping su shim"
  rm -rf "$MODPATH/system"
elif [ -e /system/xbin/su ]; then
  ui_print "- Existing /system/xbin/su detected; skipping su shim"
  rm -rf "$MODPATH/system"
fi
"""

POST_FS_DATA_SH = """#!/system/bin/sh
MODDIR=${0%/*}

bind_vendor() {
  src="$MODDIR/$1"
  dst="/$1"
  ctx="$2"
  [ -f "$src" ] && [ -f "$dst" ] || return 0
  chmod 0644 "$src"
  chcon "$ctx" "$src"
  mount -o bind "$src" "$dst"
  mount -o remount,ro,bind "$dst" 2>/dev/null || true
}

bind_vendor "vendor/lib/libaudioproxy.so" "u:object_r:vendor_file:s0"
bind_vendor "vendor/lib/hw/audio.primary.exynos9611.so" "u:object_r:vendor_file:s0"
bind_vendor "vendor/etc/audio_policy_configuration.xml" "u:object_r:vendor_configs_file:s0"
bind_vendor "vendor/etc/mixer_paths.xml" "u:object_r:vendor_configs_file:s0"
bind_vendor "vendor/etc/mixer_paths_ti.xml" "u:object_r:vendor_configs_file:s0"
"""

SU_SHIM = """#!/system/bin/sh
# ezcall-su-shim: forward EzCall's /system/bin/su lookup to Magisk su
for s in /product/bin/su /debug_ramdisk/sbin/su /sbin/su; do
  [ -x "$s" ] && exec "$s" "$@"
done
exit 1
"""

VENDOR_FILES = [
    "vendor/lib/libaudioproxy.so",
    "vendor/lib/hw/audio.primary.exynos9611.so",
    "vendor/etc/audio_policy_configuration.xml",
    "vendor/etc/mixer_paths.xml",
    "vendor/etc/mixer_paths_ti.xml",
]


def add_bytes(zf: zipfile.ZipFile, arcname: str, data: bytes, mode: int) -> None:
    info = zipfile.ZipInfo(arcname)
    info.compress_type = zipfile.ZIP_DEFLATED
    info.external_attr = (0o100000 | mode) << 16
    zf.writestr(info, data)


def main() -> None:
    OUT.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(OUT, "w", zipfile.ZIP_DEFLATED) as zf:
        add_bytes(zf, "module.prop", MODULE_PROP.encode("utf-8"), 0o644)
        add_bytes(zf, "customize.sh", CUSTOMIZE_SH.encode("utf-8"), 0o755)
        add_bytes(zf, "post-fs-data.sh", POST_FS_DATA_SH.encode("utf-8"), 0o755)
        add_bytes(zf, "system/bin/su", SU_SHIM.encode("utf-8"), 0o755)
        for rel in VENDOR_FILES:
            src = ROOT / rel
            if not src.is_file():
                raise FileNotFoundError(f"Missing vendor artifact: {src}")
            add_bytes(zf, rel, src.read_bytes(), 0o644)

    print("WROTE", OUT)
    with zipfile.ZipFile(OUT) as zf:
        for i in zf.infolist():
            print(f"  {i.filename:45s} {i.file_size:8d}  {oct(i.external_attr >> 16)}")


if __name__ == "__main__":
    main()
