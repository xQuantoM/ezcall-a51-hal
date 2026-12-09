#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
B="${HALBUILD_DIR:-$HOME/halbuild/build}"
SRC="${EXYNOS_SRC:-$HOME/halbuild/src/exynos}"
NDK="${ANDROID_NDK:-$HOME/android-ndk-r27c}"
CLANG="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/clang"
SYSROOT="$NDK/toolchains/llvm/prebuilt/linux-x86_64/sysroot"

mkdir -p "$B/gen" "$B/out"
cp "$SCRIPT_DIR/gen/"*.h "$B/gen/"

INC=(
  "-I$B/headers"
  "-I$B/gen"
  "-I$SRC/include/libaudio/audiohal_comv1"
  "-I$SRC/libaudio/audiohal_comv1/proxy"
  "-I$SRC/libaudio/audiohal_comv1/odm_specific"
  "-I$SRC/include/libaudio/audiohal"
)
CFLAGS=(
  --target=armv7a-linux-androideabi29
  "--sysroot=$SYSROOT"
  -fPIC
  -Wno-unused-parameter -Wno-unused-variable -Wno-unused-function
  -DSUPPORT_MCD_FEATURE -DSEC_AUDIO_RESAMPLER -DSEC_AUDIO_SAMSUNGRECORD
)

set +e
"$CLANG" "${CFLAGS[@]}" "${INC[@]}" -shared -Wl,-soname,libaudioproxy.so \
  -o "$B/out/libaudioproxy.so" \
  "$SRC/libaudio/audiohal_comv1/proxy/audio_proxy.c" \
  "$B/libs/libtinyalsa.so" "$B/libs/libtinycompress.so" "$B/libs/libaudioutils.so" \
  "$B/libs/libaudioroute_vendor.so" "$B/libs/libalsautils_sec.so" "$B/libs/libexpat.so" \
  "$B/libs/libcutils.so" "$B/libs/libshim_mixerparams.so" "$B/libs/libSamsungPostProcessConvertor.so" \
  -llog -ldl -lm > "$B/build_proxy.log" 2>&1
rc=$?
set -e

echo "PROXY_EXIT=$rc"
if [ "$rc" -ne 0 ]; then
  grep -E "error:|fatal error|undefined" "$B/build_proxy.log" | head -40
  exit "$rc"
fi
ls -l "$B/out/libaudioproxy.so"
