# EzCall 2-Way PSTN Call Audio for Samsung Galaxy A51 (`SM-A515F` / Exynos 9611)

Enables full, clean **2-way PSTN cellular call audio forwarding** for [EzCall](https://github.com/ehsatn/EZcall) on the Samsung Galaxy A51 (`a51` / `universal9611`, Exynos 9611) without flashing `/vendor` permanently. Everything ships as a single reversible **Magisk module** (`release/ezcall-hal-patch.zip`) that works under **SELinux Enforcing**.

Tested and verified on:
- **Device:** Samsung Galaxy A51 (`SM-A515F` / `a51`, Exynos 9611)
- **Custom ROM:** [LineageOS `24.0-20261024-UNOFFICIAL-a51`](https://github.com/Parbindar7/OTA/releases/tag/LineageOS_24-10-2026) by Parbindar7 (Android 17 / SDK 37, 32-bit audio HAL)
- **Root:** Magisk 31.1 (patched `boot.img`), SELinux Enforcing
- **Verified result (`v1.2`):** Full-volume clear 2-way voice (far-end ↔ iPhone), hardware-silent A51 codecs during forwarding, normal non-EzCall dialer calls preserved, zero relay drops across screen off/on, clean auto-reset on hangup (0 leaked PCMs), clean persistence across reboot.

---

## Folder Contents

| Path | Purpose |
|---|---|
| `release/ezcall-hal-patch.zip` | Ready-to-install Magisk module (binaries, policy, mixer XMLs, `/system/bin/su` shim) |
| `vendor/` | Exact patched `.so` libraries and XML configs packaged inside the Magisk module |
| `source/exynos-hal.patch` | Clean unified `git diff` against `LineageOS/android_hardware_samsung_slsi-linaro_exynos` (`e9816cf6`) |
| `source/gen/` | Reconstructed & ABI-unified Exynos 9611 headers (`audio_devices.h`, `audio_tables.h`, `audio_pcm.h`, `audio_streams.h`, `audio_usages.h`, etc.) |
| `source/stock/` | Original unpatched `audio_policy_configuration.xml` and `mixer_paths*.xml` for diffing |
| `source/build_proxy.sh`, `build_hal.sh`, `patch_mixer_xml.py`, `make_hal_module.py` | Standalone NDK build, mixer XML generator, and Magisk packaging scripts |
| `scripts/` | On-device verification & helper scripts (`checkhal4.sh`, `killtest2.sh`, `test_intercept2.sh`, `livecheck.sh`, `restoremix.sh`, `deploy_all.sh`) |
| `journey.md` | Full chronological reverse-engineering and debugging log |

---

## Quick Install (Galaxy A51)

### Prerequisites
1. **Galaxy A51 (`SM-A515F`)** running **[LineageOS 24.0 (`20261024-UNOFFICIAL-a51`)](https://github.com/Parbindar7/OTA/releases/tag/LineageOS_24-10-2026)** (or another Exynos 9611 AOSP/LineageOS ROM with the same 32-bit `audio.primary.exynos9611.so` + `libaudioproxy.so` HAL).
   > **Note for stock One UI users:** Stock Samsung One UI uses a different proprietary audio stack and requires unlocking the bootloader + flashing LineageOS + Magisk first.
2. **Magisk root** installed:
   - Extract `boot.img` from your LineageOS ROM zip.
   - Patch it inside the Magisk app (`Install` → `Select and Patch a File`), then flash the patched `boot.img` via TWRP/Heimdall/Odin.
   - Confirm root works (`su -c id` returns `uid=0`).
3. **Backup** your stock `boot.img` before starting.

### Step 1 — Install the Magisk Module
- Copy `release/ezcall-hal-patch.zip` to the phone (e.g. `/sdcard/ezcall-hal-patch.zip`).
- Open **Magisk** → **Modules** → **Install from storage** → select `ezcall-hal-patch.zip`.
  - Or via ADB:
    ```sh
    adb push release/ezcall-hal-patch.zip /sdcard/ezcall-hal-patch.zip
    adb shell "su -c 'magisk --install-module /sdcard/ezcall-hal-patch.zip'"
    ```
- **Reboot** the A51.

### Step 2 — Install Official EzCall
- Download and install the latest **official** Android Sender APK from [github.com/ehsatn/EZcall/releases](https://github.com/ehsatn/EZcall/releases).
- Open EzCall on the A51:
  1. Grant phone/call/microphone/Bluetooth permissions.
  2. Choose **Direct root** setup (grant Magisk superuser "Allow forever").
  3. Turn Bluetooth ON and pair your iPhone (or receiver phone) via QR code.
- Place a test PSTN call from the receiver and confirm audio works cleanly in both directions with no leak on the A51.

> **Why official EzCall works (no fork required):** Earlier testing in `journey.md` hit `HandsetIsolationException` (`getMicMute error -38`) when Android fell back to the stub HAL (`audio.primary.default.so`), and initial bring-up used a temporary fork APK. With this patched Exynos HAL loaded cleanly under SELinux Enforcing, `adev_set_mic_mute` and `adev_get_mic_mute` are implemented natively (returning `0` and reporting muted state to Android while keeping RIL cellular TX unmuted during injection), so official `ehsatn/EZcall` releases work without a fork.

### Step 3 — Verify (Optional, via ADB)
Push `scripts/checkhal4.sh`, `scripts/killtest2.sh`, and `scripts/test_intercept2.sh` to `/data/local/tmp/` and run:
```sh
adb shell "su -c 'sh /data/local/tmp/checkhal4.sh'"
# Expected: exynos9611 maps: 4, default maps: 0

adb shell "su -c 'sh /data/local/tmp/killtest2.sh'"
# Expected: ezcall_audio: Ready, sdk=37, intercept=true
```

---

## Rollback

Everything is bind-mounted at boot by Magisk (`post-fs-data.sh`) — `/vendor` is never modified on disk.
To revert to 100% stock audio at any time:
1. Open **Magisk** → **Modules** → toggle **OFF** *EzCall PSTN Call Audio HAL Patch*.
2. **Reboot**.

---

## How It Works (Exynos 9611 ABOX Architecture)

Stock LineageOS for `a51` lacks `AUDIO_DEVICE_OUT_TELEPHONY_TX` in `audio_policy_configuration.xml` and leaves `ASTREAM_PLAYBACK_INCALL_MUSIC` / `ASTREAM_CAPTURE_CALL` unwired in the SLSI HAL and `mixer_paths.xml`.

This patch wires both directions directly inside the Exynos 9611 ABOX DSP using hardware paths derived from Samsung's stock `call_forwarding_primary` and `incall_nb-bt-sco-headset-in` mixer definitions:

- **Uplink TX (iPhone → Cellular Modem):**
  `EzCall AudioTrack (TELEPHONY_TX)` → `RDMA1 (pcmC0D1p, 48 kHz stereo, 960×4)` → `ABOX SPUS OUT1 = SIFS2` → `ABOX SIFS2 = "SPUS OUT1"` → `ABOX UAIF3 SPK = SIFS2` *(dummy unconnected UAIF3 DAPM clock sink — zero local speaker/earpiece leak)* → `ABOX NSRC1 = SIFS2` → `ABOX SIFM1 = WDMA` (`WDMA2 / pcmC0D10c`) → **Modem TX**.
  *(Because `NSRC1` switches away from `UAIF0`, the A51 physical mic is physically disconnected during injection.)*

- **Downlink RX (Cellular Modem → iPhone):**
  **Modem RX** (`RDMA4 / pcmC0D4p`) → internal `UAIF4` loopback → `ABOX NSRC0 = UAIF4` → `ABOX SIFM0 = WDMA` (`WDMA1 / pcmC0D9c`) → `EzCall AudioRecord (TELEPHONY_RX / VOICE_DOWNLINK)` → BLE relay → **iPhone**.

### Key Fixes Included in `source/exynos-hal.patch`
1. **Policy, stream wiring & ABI alignment:** Exposes `AUDIO_DEVICE_OUT_TELEPHONY_TX` (`voice_tx`, locked to `48 kHz stereo` so AudioFlinger resamples/upmixes cleanly) alongside `Voice Call Mic` (`AUDIO_DEVICE_IN_TELEPHONY_RX`), wires `ASTREAM_PLAYBACK_INCALL_MUSIC` → `RDMA1` (`pcmC0D1p`) and `AUSAGE_INCALL_DOWNLINK` → `WDMA1` (`pcmC0D9c`, including `proxy_reconfig_capture_usage()`), and unifies HAL↔proxy `audio_streams.h`, `audio_usages.h`, `audio_devices.h`, and `audio_tables.h` enums.
2. **Stock `pcm_config_*` alignment (`source/gen/audio_pcm.h`):** Matches exact stock A51 `libaudioproxy.so` configs (`voicerx`/`voicetx` at `48 kHz stereo, period 480, stop_threshold=UINT_MAX`; playback streams at `48 kHz stereo, period 960, start=3840, stop=3840`) and fixes `pcm_format_from_audio_format()` / `audio_format_from_pcm_format()`.
3. **Crash, deadlock & Calliope DSP protection:**
   - Guards `disable_loop_pcmnode()` with `pcm_is_ready()` so failed `pcm_open()` (`&bad_pcm`) never segfaults `pcm_stop()`.
   - Uses per-instance mutex tracking in `update_call_stream()` so concurrent `incall_music` or `callrec_in` streams never leak locks or deadlock `audioserver`.
   - Restores stock `PRIMARY_CAPTURE_DEVICE=9`, stops pre-call `primary_in` and returns frame-paced silence during `IN_CALL` so non-call-recording capture never opens `WDMA1` with `NSRC0=RESERVED` or blocks EzCall downlink (`EBUSY`), and ensures `proxy_open_capture_stream()` sets `ABOX NSRC0=UAIF4` + `ABOX SIFM0=WDMA` before opening `pcmC0D9c`.
   - Preserves active CP call capture route in `adev_set_route()`.
4. **Normal-call mic preservation, dual-stream TX, RIL mute/unmute & clean hangup teardown:**
   - Defers `incall_music` activation from `out_set_parameters()` to `out_write()` on real non-zero audio so normal non-EzCall dialer calls keep their physical microphone (`UAIF0 → NSRC1`).
   - Ignores all-zero silence before claiming `D1p` in `incall_music` `out_write()`, guards `out_standby()` and `adev_close_output_stream()` against a second active `incall_music` stream, restores `adev->mic_mute` to RIL on standby/close, and auto-recovers `D1p` on write error without busy-spinning.
   - Suppresses `SecRilSetTxMute(true)` only while `incall_music` is actively injecting via `SIFS2 → NSRC1`, keeps `SecRilSetVoiceVolume` at full scale (`1.0`, step 5/5) while `incall_music` is active (with local earpiece/speaker/headphone codecs hardware-disabled via `incall-hearing-aid` so EzCall's local volume mute never attenuates downlink audio to the iPhone and zero local audio leaks), and tears down `D4p`/`D10c`/`D11c` on any exit from `AUDIO_MODE_IN_CALL` (including `RINGTONE` and `CALL_SCREEN`).
5. **SELinux, read-only bind mounts & safe `su` shim:** `make_hal_module.py` packages vendor files `0644`; `post-fs-data.sh` applies `u:object_r:vendor_file:s0` / `u:object_r:vendor_configs_file:s0` and remounts bind mounts read-only; `customize.sh` only installs `/system/bin/su` when no existing `/system/bin/su` or `/system/xbin/su` is present.

---

## Rebuilding from Source (Optional)

You do **not** need a 150 GB full LineageOS sync. The binaries build standalone in WSL/Linux with Android NDK r27c:

1. Clone the upstream Exynos HAL repo at the base commit and apply our patch:
   ```bash
   git clone --depth=50 https://github.com/LineageOS/android_hardware_samsung_slsi-linaro_exynos ~/halbuild/src/exynos
   cd ~/halbuild/src/exynos
   git checkout e9816cf6ed8123a2f20ea334641794a0e64b1e7f
   git apply /path/to/repo/source/exynos-hal.patch
   ```
2. Pull the stock vendor link dependencies (`libtinyalsa.so`, `libtinycompress.so`, `libaudioutils.so`, `libaudioroute_vendor.so`, `libalsautils_sec.so`, `libexpat.so`, `libcutils.so`, `libprocessgroup.so`, `libshim_mixerparams.so`, `libSamsungPostProcessConvertor.so`) from your device's `/vendor/lib/` into `~/halbuild/build/libs/`, plus AOSP audio headers into `~/halbuild/build/headers/`.
3. Run `source/build_proxy.sh` followed by `source/build_hal.sh` (proxy first — HAL links against `libaudioproxy.so`; both scripts copy `source/gen/*.h` automatically). Copy the built `.so` files into `vendor/lib/` and run `source/patch_mixer_xml.py` if regenerating mixer XMLs from `source/stock/`.
4. Repackage `release/ezcall-hal-patch.zip` using `python3 source/make_hal_module.py`.

---

## Troubleshooting

- **`intercept=false` after reboot:** Run `scripts/checkhal4.sh`. If `exynos9611 maps: 0` / `default maps: 4`, check `logcat` for `tcontext=u:object_r:unlabeled` — make sure `.so` files have `u:object_r:vendor_file:s0`.
- **No sound / stuck tone after experimenting:** Reboot to reset the Exynos Calliope ABOX DSP, or run `scripts/restoremix.sh` if mixer controls were altered manually.
- **Official EzCall reports handset isolation warning on a future update:** Verify `checkhal4.sh` shows the patched Exynos HAL is loaded (not `default`). If an upstream EzCall update adds a new device-specific check, inspect `logcat -s EzcallRelay` and check `journey.md`.

---

## License & Credits

- Patch, build scripts, and documentation are licensed under the [Apache License 2.0](LICENSE) (matching upstream AOSP / [LineageOS `android_hardware_samsung_slsi-linaro_exynos`](https://github.com/LineageOS/android_hardware_samsung_slsi-linaro_exynos)).
- Built and tested for [EzCall](https://github.com/ehsatn/EZcall) on [Parbindar7's LineageOS 24.0 (`a51`)](https://github.com/Parbindar7/OTA/releases/tag/LineageOS_24-10-2026). Stock vendor XML configs under `source/stock/` originate from that ROM build.
