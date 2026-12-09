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
  "-I$SRC/include/libaudio/audiohal"
  "-I$SRC/libaudio/audiohal"
  "-I$SRC/libaudio/audiohal/audioril-sec"
  "-I$SRC/libaudio/audiohal/audioril-sec/include"
)
CFLAGS=(
  --target=armv7a-linux-androideabi29
  "--sysroot=$SYSROOT"
  -fPIC
  -Wno-unused-parameter -Wno-unused-variable -Wno-unused-function
  -DSEC_AUDIO_SAMSUNGRECORD -DSEC_AUDIO_RESAMPLER
)

set +e
"$CLANG" "${CFLAGS[@]}" "${INC[@]}" -shared -Wl,-soname,audio.primary.exynos9611.so \
  -o "$B/out/audio.primary.exynos9611.so" \
  "$SRC/libaudio/audiohal/audio_hw.c" \
  "$SRC/libaudio/audiohal/factory_manager.c" \
  "$SRC/libaudio/audiohal/voice_manager_sec.c" \
  "$SRC/libaudio/audiohal/audioril-sec/secril_interface.c" \
  "$B/out/libaudioproxy.so" "$B/libs/libcutils.so" "$B/libs/libprocessgroup.so" \
  -llog -ldl -lm > "$B/build_hal.log" 2>&1
rc=$?
set -e

echo "HAL_EXIT=$rc"
if [ "$rc" -ne 0 ]; then
  grep -E "error:|fatal error|undefined" "$B/build_hal.log" | head -40
  exit "$rc"
fi
ls -l "$B/out/audio.primary.exynos9611.so"
