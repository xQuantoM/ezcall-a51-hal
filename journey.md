# EzCall PSTN 2-Way Call Audio — Journey Log (Galaxy A51 / universal9611)

Last updated: 2026-12-08 ~04:35 (COMPLETE — full 2-way PSTN call audio verified!)
Status: **FULL 2-WAY PSTN AUDIO WORKING CLEANLY (TX iPhone → far-end confirmed, RX far-end → iPhone confirmed, zero A51 leak, zero relay cycling, zero HAL/proxy/ABOX errors across screen off/on).**
All live files in `/data/adb/modules/ezcall-hal-patch/` match [release/ezcall-hal-patch.zip](release/ezcall-hal-patch.zip) and `/sdcard/ezcall-hal-patch.zip` byte-for-byte with valid SELinux labels. See §19.

---

## 1. Goal & constraints

- Enable EzCall 2-way PSTN audio: Galaxy A51 (sender, LineageOS) ↔ iPhone/second phone
  (receiver), so the far-end third party hears injected audio and the receiver hears far-end audio.
- **Limited data plan: 10 GB total.** Full LineageOS ROM sync (~150 GB) explicitly rejected.
  Total spent so far (stated at the time): ~2.5 GB at the WSL→Windows switch, plus later
  Windows-side downloads (JDK 21 ~205 MB, cmdline-tools ~143 MB, SDK platform/build-tools).
- User has A51 sender + iPhone/second phone physically available for live-call tests.
- User slept/was away for part of the work; assistant continued autonomously with
  **reversible changes only** (no persistent vendor flashing; rollback = disable Magisk module).
- No persistent vendor flashing preferred. Everything ships as a Magisk module with bind mounts.

## 2. Devices / versions

- Device: `SM-A515F` / `a51`, Android 17 SDK 37, LineageOS `24.0-20261024-UNOFFICIAL-a51`,
  fingerprint spoofed stock `A515FXXU5GVK6`.
- EzCall Sender on device: stock `0.1.64`, replaced by locally built fork (same versionName).
- HAL module on device is 32-bit: `/vendor/lib/hw/audio.primary.exynos9611.so` + `/vendor/lib/libaudioproxy.so`.
- Magisk 31.1 installed via on-device `magiskboot` patch of stock `boot.img` taken from the
  ROM zip (`lineage-24.0-20261024-UNOFFICIAL-a51.zip` from [Parbindar7/OTA `LineageOS_24-10-2026`](https://github.com/Parbindar7/OTA/releases/tag/LineageOS_24-10-2026)),
  flashed in TWRP, readback MD5-verified, `su -c id` → `uid=0 context=u:r:magisk:s0`.
  Backups: `RES\magisk\boot.img`, `RES\magisk\magisk_patched-boot.img`.

## 3. Phase 1 — Diagnosis (stock failure)

- EzCall component reported: `ezcall_audio: Ready, sdk=37, intercept=false`.
- Root cause identified as **ROM audio policy/HAL**, not EzCall settings, kernel, or setup
  method (root/Shizuku/USB/Wireless all irrelevant).
- Stock policy had **no `TELEPHONY_TX`** output (Earpiece/Speaker only); input “Voice Call Mic”
  already is `AUDIO_DEVICE_IN_TELEPHONY_RX`. `isPstnCallAudioInterceptable()` (hidden
  `AudioManager` API used by EzCall) requires both TX and RX.
- Samsung SLSI HAL contained dead scaffolding: `AUSAGE_INCALL_MUSIC` / `ASTREAM_CAPTURE_CALL`
  types existed but no PCM device mapping, no mixer paths, no policy Telephony TX.
- Kernel ABOX/SIFS path exists and was not the blocker.

## 4. Phase 2 — Live ALSA/mixer experiments (root, on-device)

Method notes: `/dev/snd/*` access required audioserver SELinux context
(`su -Z u:r:audioserver:s0`) during permissive experiments; later used plain `su` scripts.

Proven facts:
- Mid-call stock ownership: audioserver/HAL exclusively holds `pcmC0D4p` (baseband playback),
  `pcmC0D10c` (baseband capture), `pcmC0D11c` (mic/VOICE_CALL capture). All other PCMs closed.
- Spare RDMA playback D0/D1/D2/D3 routes via `SPUS OUTn=SIFS0` to the **local earpiece only**
  (acoustic pickup ruled out; D6/D7 error). D4p is the only modem-bound playback PCM and is busy.
- **Downlink tap proven digitally:** `ABOX NSRC0=UAIF4` → capture `pcmC0D9c` (WDMA1) captured
  far-end speech (WAV RMS ~2000, peaks ~12000, ~32 kHz EVS-like frames). Restored afterwards.
- Uplink mixer tricks ruled out: UAIF1 proxy, SIFS1/SIFS2 mux into NSRC1 — far end heard nothing.
- Stock mid-call mixer: `UAIF0 SPK=SIFS0`, `NSRC1=UAIF0` (mic → D10c), `NSRC2=UAIF4` (→ D11c HAL
  downlink), `SPUS OUT0-5=SIFS0`, `OUT6=SIFS2`, `OUT7=SIFS1`.

## 5. Phase 3 — HAL patch design & standalone build

Decision: patch the HAL instead of kernel work; build **standalone with NDK clang** instead of
full ROM sync (data limit). Source: shallow clone of the exynos HAL tree in WSL
(`~/halbuild/src/exynos`), generated headers reconstructed (`audio_pcm.h`, `audio_mixer.h`,
`audio_abox.h` in `hal-src/gen/` + copies in build dirs) from mixer_paths/dump/proxy usage.

Patch design:
- HAL core (`audio_hw.c`): `AUDIO_DEVICE_OUT_TELEPHONY_TX` → `ASTREAM_PLAYBACK_INCALL_MUSIC` /
  `AUSAGE_INCALL_MUSIC`; allow `VOICE_DOWNLINK` / `TELEPHONY_RX` input → `ASTREAM_CAPTURE_CALL`.
- Proxy (`audio_proxy.c`): incall-music case on RDMA2 (`INCALL_MUSIC_PLAYBACK_DEVICE=2`,
  `pcm_config_incall_music` 48 kHz stereo); downlink tap on D9c
  (`AUSAGE_INCALL_DOWNLINK` → `INCALL_DOWNLINK_DEVICE=9`, own pcm config).
- Policy (`audio_policy_v3.xml`): Telephony Tx output added; duplicate Telephony Rx port avoided.
- Mixer paths: `incall_music-*` (playback) and `callrecord_downlink-*` (capture) added to stock
  `mixer_paths.xml` → `patched_mixer_paths.xml` (+ `_ti` variant).

Build blockers fixed during this phase:
- Missing `-DSEC_AUDIO_SAMSUNGRECORD` → `cannot locate symbol "proxy_get_last_format"` at load.
- Duplicate `AUDIO_DEVICE_IN_TELEPHONY_RX` devicePort (Voice Call Mic already is TELEPHONY_RX)
  → audio policy load failure `-22`.
- (Later, see §8) `-DSEC_AUDIO_PARAM_UPDATE` guess caused undefined `init_audio_param` — stock
  proxy does not define it; removed.

Build scripts: `hal-src/build_proxy.sh`, `hal-src/build_hal.sh` (copied to WSL `~/` before use).
Outputs: `hal-src/out/libaudioproxy.so`, `hal-src/out/audio.primary.exynos9611.so`.
Rebuild order: proxy first, then HAL (HAL links against the proxy .so).

## 6. Phase 4 — Magisk module deployment

- Module `ezcall-hal-patch` (`hal-src/ezcall-hal-patch.zip`, built by `make_hal_module.py`):
  bind-mounts via `post-fs-data.sh`: `libaudioproxy.so`, `audio.primary.exynos9611.so`,
  `audio_policy_configuration.xml`, `mixer_paths.xml`, `mixer_paths_ti.xml`; plus a
  `system/bin/su` overlay script exec'ing `/product/bin/su` or `/debug_ramdisk/sbin/su`.
- **Rollback:** Magisk app → Modules → disable “EzCall PSTN Call Audio HAL Patch” → reboot.
- Toybox quirks (important): one bind mount per `su -c` invocation is reliable; `umount` of some
  binds returns “Operation not permitted” (remount-over works); inline `su -c` commands with
  `$(...)`, `|` and `$vars` get mangled by PowerShell quoting — use script files pushed to the
  device (`/data/local/tmp/*.sh`) instead. `pkill -x ezcall_audio` does NOT match (process comm
  is `main`); use `pidof ezcall_audio` + `kill -9 <pid>`.
- Deploying a new HAL .so while mapped fails ETXTBSY: kill the HAL service pid
  (`pidof android.hardware.audio.service`, `kill -9`) so init restarts it after the copy
  (see `deployhal.sh` / `deployproxy.sh` / `deploymixer.sh`).

## 7. Phase 5 — EzCall fork

- Stock EzCall fails with `HandsetIsolationException` / UI “Android couldn't keep audio off the
  sending phone” because Samsung HAL `getMicMute` returns ENOSYS
  (`AudioFlinger: getMicMute/setMicMute error -38`).
- Fork source patched locally + WSL copy
  (`EZcall-main\android\...\CallAudioServer.kt`): `silence()` / `keepSilentUntilIdle()` /
  route-watch no longer hard-fail on mic-mute/isolation verification; warnings logged instead.
- Build moved from WSL (~20 KB/s, throttled) to Windows (~2 MB/s): JDK 21 at
  `hal-src\jdk21-extract\jdk-21.0.13.1+2`, SDK at `hal-src\android-sdk`
  (platforms;android-36, build-tools;36.0.0; `local.properties` sdk.dir set).
  `gradlew.bat :app:assembleDebug` succeeded; APK installed over stock (uninstall first —
  debug signature). After fork install user must re-pair iPhone (QR) and re-grant root.

## 8. Phase 6 — Live-test failures & fixes (the long tail)

Each entry: symptom → root cause → fix. All verified on-device unless marked open.

1. **Stub HAL fallback / silent calls.** Patched HAL never loaded; HAL service silently used
   `audio.primary.default.so`. Cause: bind-mounted libs carried label `vendor_lib_file`, which
   does not translate in this policy → kernel reported them `unlabeled` → `hal_audio_default`
   denied `getattr` (Enforcing) → dlopen skipped, fallback to stub. Evidence: audit
   `tcontext=u:object_r:unlabeled`, stock libs are `vendor_file`. **Fix:** label libs
   `u:object_r:vendor_file:s0` (in `make_hal_module.py` post-fs-data + live `restorecon`).
   Note: `ls -Z` showed `vendor_lib_file` (xattr present) while kernel audits said `unlabeled` —
   the stored type simply isn't valid for files here.
2. **`init_audio_param` undefined symbol.** Guessed `-DSEC_AUDIO_PARAM_UPDATE` in proxy build;
   stock proxy doesn't define it and the clone's call site is inside that ifdef. **Fix:** remove
   the define (also the Windows-copy vs WSL stale-script trap: always re-copy build scripts).
3. **HAL crash-loop `FORTIFY: fread: null FILE*` in `proxy_set_board_info`.** It opens relative
   path `vendor/etc/audio_board_info.xml`, which **does not exist anywhere on this ROM**, then
   falls through to `fread(NULL)`. **Fix:** return early when `fopen` fails (board info unused
   for our routing). This crash masked everything else until fixed.
4. **Stream-enum mismatch HAL↔proxy.** HAL built against `include/libaudio/audiohal/audio_streams.h`
   (extra `ASTREAM_PLAYBACK_USB_DEVICE` → incall-music = **9**, direct = 10); proxy against
   `audiohal_comv1` (incall-music = **8**, direct = 9). Proxy rejected Telephony Tx as
   “unknown stream type(9)”, APM logged “Cannot open output stream for TELEPHONY_TX”,
   `intercept=false` with the real HAL. **Fix:** ship the audiohal `audio_streams.h` copy in
   `hal-src/gen/` (both builds search gen/ first) and rebuild the proxy → `opened Proxy Stream(incall_music)`, `intercept=true`.
5. **Usage-enum mismatch HAL↔proxy.** `audio_usages.h` also differs between the header sets
   (comv1 has extra `AUSAGE_CALL_FORWARDING_PRIMARY`, `AUSAGE_SPECTRO`, `AUSAGE_LISTENBACK`,
   `AUSAGE_REMOTE_MIC`, `AUSAGE_USB_FM_RADIO`, shifting `AUSAGE_INCALL_*`). Full audiohal-first
   proxy build fails (missing comv1 definitions: `VOLUME_TYPE_*`, `AUSAGE_REMOTE_MIC`, …).
   **Fix:** gen-override `audio_usages.h` for the proxy = audiohal version with the 5 comv1-only
   enumerators **appended** before `AUSAGE_NONE` (HAL never sends those values, so checks against
   them stay false). Comv1-only refs in proxy are inside `#ifdef SUPPORT_QUAD_MIC` (not defined).
6. **Audioserver abort “Error frame size was 0 but must be greater than zero”.** Crash-loop when
   APM created the Telephony Tx patch: `PatchPanel::createAudioPatch_l → AudioStreamOut::open`.
   Cause: HAL only backfilled zero stream config from the proxy for USB/AUX streams; patch opens
   incall-music with a zeroed config → frame size 0. **Fix:** include
   `ASTREAM_PLAYBACK_INCALL_MUSIC` in that backfill condition in `audio_hw.c`.
7. **TX stream stuck forever after first failed open.** First write at audioserver start (no call)
   fails to open RDMA2; `out_write` left status `STATUS_READY`, so every later write returned 0
   without retrying (AudioFlinger err counter climbed; D2p stayed closed). **Fixes in `out_write`:**
   reset status to `STATUS_STANDBY` on `proxy_open_playback_stream` failure (retry next write), and
   for incall-music when **not** in CP call mode discard silence (`return bytes`, status back to
   STANDBY) without opening the PCM (avoids idle retry/log spam; opens when a call is active).
8. **Downlink tap config EINVAL.** `pcm_config_incall_downlink` was 32 kHz mono period 640 →
   `pcm_start: cannot prepare channel: Invalid argument`. Changed to 48 kHz stereo/1024 — still
   EINVAL, proving config was **not** the root cause (see #9/#10). Grid test via tinycap (services
   stopped) later showed **every** rate/channel/period combo prepares fine on D9c when routed.
9. **Missing capture route paths.** Proxy looked up `incall_music-handset-mic` (HAL passes
   incall-music usage for capture routing) but we had only defined `callrecord_downlink-*`.
   Route never applied → `ABOX NSRC0=RESERVED` → D9c prepare EINVAL (proven directly:
   tinycap with NSRC0=RESERVED → start error; NSRC0=UAIF0 → captures). **Fix:** added
   `incall_music-mic`, `incall_music-handset-mic`, `incall_music-speaker-mic`,
   `incall_music-headset-mic`, `incall_music-bt-sco-headset-in`, `incall_music-usb-headset-mic`,
   `incall_music-2nd-mic`, `incall_music-dualmic` paths (NSRC0=UAIF4, SIFM0=WDMA) to both
   `patched_mixer_paths.xml` and `patched_mixer_paths_ti.xml`, deployed live.
10. **`PRIMARY_CAPTURE_DEVICE` reconstruction error (9 → 10).** Our generated header guessed 9
    (WDMA1/NSRC0); stock mic capture is D10c (NSRC1=UAIF0→D10c). Idle `primary_in` flapped with
    prepare EINVAL because its route drives NSRC1 while the proxy opened D9c (NSRC0 reserved).
    **Fix:** `PRIMARY_CAPTURE_DEVICE 10` in `gen/audio_pcm.h`, proxy rebuilt/redeployed;
    verified 0 prepare failures at idle, `primary_in` opens D10c.
11. **TX destination wrong bus (local echo).** With `SPUS OUT2=SIFS0`, user heard iPhone voice on
    the **A51 earpiece** but far end got nothing — SIFS0 is the playback mixer to UAIF0 SPK.
    **Change made:** `incall_music-*` paths now set `ABOX SPUS OUT2=SIFS1`. Result: RDMA2 prepare
    now EINVALs during calls (`incall_music-proxy_write_playback_buffer: failed to write … cannot
    prepare channel`) and EzCall relay tears down every ~5 s. **Open — see §10.**

Also observed (not yet fixed, appears non-fatal):
- **Two incall-music output threads** (patch output + direct output). The standby one retries
  `pcm_open` on D2 every write period → “cannot open device 2: Device or resource busy” spam while
  the active one holds D2p RUNNING. Harmless to audio so far; consider a HAL guard later
  (discard writes if another incall stream is already playing).
- `connectTelephonyRxAudioSource: failed to start audio source (-38)` — APM patch-side RX connect
  returns ENOSYS from the Samsung HAL `create_audio_patch`. EzCall's downlink path uses its own
  AudioRecord (TELEPHONY_RX input thread shows active), so this log appears non-fatal.
- Missing optional paths (logged, non-fatal): `gain-incall_music-handset`,
  `gain-incall_music-handset-mic`, `none`. TX was audible locally without them.
- `primary_in` prepare EINVAL bursts at relay-cycle boundaries when NSRC1 is momentarily
  RESERVED (mic unrouted between cycles) — transient; mic is muted by EzCall during relay.

## 9. Current verified state

- Clean reboot: SELinux Enforcing, patched HAL loads (`exynos9611` mapped ×4, no default stub),
  audioserver stable, no crash loops at idle.
- Policy lists Telephony Tx/Rx; EzCall component reports **`intercept=true`** with the real HAL.
- In active call windows (latest snapshot 13:24): `NSRC0=UAIF4`, `SIFM0=WDMA`,
  `SPUS OUT2=SIFS1`, D9c RUNNING, D2p opens (SETUP/RUNNING depending on window).
- User reports: iPhone voice **heard on A51** with OUT2=SIFS0 (local earpiece). With OUT2=SIFS1:
  relay cycles every few seconds; far-end audibility not confirmed.
- Module zip on device (`/sdcard/ezcall-hal-patch.zip`) and in `hal-src/` rebuilt with the latest
  binaries + mixer files (SIFS1 variant). **Live module dir files = zip contents** (deployed by copy).

## 10. Immediate next step (TX modem-uplink routing)

> **Update:** the mux-select part of this plan was implemented and deployed (§14.2) — D2p RUNNING,
> far end still silent. The remaining step is the decisive tone-grid experiment in §16. Keep the
> analysis below for context.

Topology learned from stock `mixer_paths.xml` header + paths:
- Board: UAIF0=codec, UAIF1=None, UAIF2=speaker amp, UAIF3=None, UAIF4=loopback (modem downlink in).
- `SIFS0` = playback **mixer** (sums OUT0–5 → UAIF0 SPK earpiece).
- `SIFS1` = playback **Mux1**, `SIFS2` = Mux2. Each mux has a source-select control
  (`ABOX SIFS1` = `SPUS OUT7` in `route-rdma7-to-sifs1`, which also sets `OUT7=SIFS1`),
  and a destination UAIF (`route-sifs1-to-uaif1`: `UAIF1 SPK=SIFS1`;
  `route-sifs1-to-uaif2` for speaker).

Hypothesis: RDMA2 prepare EINVALs because we set `OUT2=SIFS1` but Mux1 still selects OUT7
(and UAIF1 SPK is RESERVED). **Planned fix:** in `incall_music-handset`/`-headset` paths add:
```
<ctl name="ABOX SIFS1" value="SPUS OUT2" />
<ctl name="ABOX UAIF1 SPK" value="SIFS1" />
```
(keep `OUT2=SIFS1`). First verify enum strings via script-file tinymix reads
(`ABOX SIFS1`, `ABOX SIFS0`, `ABOX UAIF1 SPK`) — inline `su -c` tinymix calls fail with
“inaccessible or not found” due to quoting; use pushed script files.
For speaker variants, Mux1 already feeds UAIF2 — change only the mux select there, or leave.

If SIFS1/UAIF1 still fails: try SIFS2 (+ `ABOX SIFS2=SPUS OUT2`, destination UAIF? check
`route-sifs2-*` paths), and/or add `gain-incall_music-*` paths copied from stock `gain-handset`.
Ultimate fallback per original plan: HAL-side mixing of injected samples into the call path
(UAIF1 as CP Tx interface) — needs DSP path analysis.

Test protocol per iteration: fresh call iPhone EzCall → 2nd phone answer; check separately
(1) far-end 2nd phone hears iPhone? (2) 2nd-phone voice heard on iPhone? (3) A51 earpiece echo?
Mid-call snapshot script: `activesnap.sh` (waits for D9c RUNNING, dumps NSRC0/1/2, OUT2, SIFM0).

## 11. Key files

| Path | Role |
|---|---|
| `hal-src/journey.md` | This log |
| `hal-src/HAL_PATCH_PLAN.md` | Original plan + proven facts |
| `hal-src/MORNING_SUMMARY.md` | Earlier overnight summary |
| `hal-src/build_proxy.sh` / `build_hal.sh` | WSL clang builds (copy to `~/` in WSL first) |
| `hal-src/gen/` | Reconstructed headers incl. `audio_pcm.h`, `audio_streams.h` (audiohal copy), `audio_usages.h` (audiohal + appended comv1-only enums) |
| `hal-src/out/*.so` | Built HAL + proxy (deploy sources) |
| `hal-src/audio_policy_v3.xml` | Policy with Telephony Tx (no duplicate Rx) |
| `hal-src/patched_mixer_paths.xml` / `_ti.xml` | Mixer paths incl. EzCall additions |
| `hal-src/make_hal_module.py` | Builds `ezcall-hal-patch.zip` (labels `vendor_file`/`vendor_configs_file`) |
| `hal-src/ezcall-hal-patch.zip` | Magisk module (also pushed to `/sdcard/`) |
| `hal-src/live_call_log.txt` | Early capture with ENOSYS evidence |
| `EZcall-main\android\...\CallAudioServer.kt` | Fork-patched EzCall source |
| WSL `~/halbuild/src/exynos` | HAL clone with patches (`git diff` shows all changes) |
| Device `/data/local/tmp/*.sh` | Probe/deploy scripts (probe_pcm, livecheck, activesnap, deployhal/proxy/mixer, killtest2) |

## 12. Build / deploy quick reference

```powershell
# Rebuild proxy (gen headers are copied in by the script), then HAL:
wsl -d Ubuntu -- bash -c 'bash ~/build_proxy.sh; bash ~/build_hal.sh; cp ~/halbuild/build/out/libaudioproxy.so ~/halbuild/build/out/audio.primary.exynos9611.so <workspace>/hal-src/out/'

# Deploy .so files (kills HAL so init restarts it with new binaries; run deployhal.sh after pushing audiohal_new.so, deployproxy.sh for proxy)
adb push hal-src\out\libaudioproxy.so /data/local/tmp/libaudioproxy_new.so
adb push hal-src\out\audio.primary.exynos9611.so /data/local/tmp/audiohal_new.so
adb shell 'su -c "sh /data/local/tmp/deployproxy.sh"'   # proxy
adb shell 'su -c "sh /data/local/tmp/deployhal.sh"'     # HAL (also copies audiohal_new.so)

# Deploy mixer paths only:
adb push hal-src\patched_mixer_paths.xml /data/local/tmp/mixer_paths_new.xml
adb push hal-src\patched_mixer_paths_ti.xml /data/local/tmp/mixer_paths_ti_new.xml
adb shell 'su -c "sh /data/local/tmp/deploymixer.sh"'

# EzCall intercept check (kills running component first):
adb shell 'su -c "sh /data/local/tmp/killtest2.sh"'

# Android fork APK:
$env:JAVA_HOME="<workspace>\hal-src\jdk21-extract\jdk-21.0.13.1+2"
cd EZcall-main\android; .\gradlew.bat :app:assembleDebug --no-daemon
```

## 13. Error-string glossary (search logcat for these)

- `intercept=false` — framework can't see/open Telephony Tx+Rx (policy or HAL stream failure).
- `unknown stream type(9)` — stream enum mismatch (see §8.4).
- `Cannot open output stream for devices AUDIO_DEVICE_OUT_TELEPHONY_TX` — APM rejected TX stream.
- `Error frame size was 0` — audioserver abort, zeroed stream config (§8.6).
- `cannot prepare channel: Invalid argument` — DSP prepare rejected PCM (route/config; §8.8–8.10).
- `cannot open device N for card 0: Device or resource busy` — PCM held by another stream.
- `unable to find path '…'` — missing mixer path (audio_route).
- `getMicMute: error -38` — Samsung HAL mic-mute ENOSYS (why the EzCall fork exists).
- `connectTelephonyRxAudioSource: failed to start audio source (-38)` — APM patch RX connect ENOSYS.
- `FORTIFY: fread: null FILE*` — board-info crash (§8.3).
- `tcontext=u:object_r:unlabeled` — SELinux label translation failure (§8.1).
- EzRelay log lines (tag `EzcallRelay`, app pid): “Cellular audio streams opened; offering 40ms
  downlink” → “Receiver ready; activating cellular audio” → “Call audio active in normal mode”;
  teardown shows “GATT discovery resumed after call audio” then “Opening Normal SIM audio” (~7 s cycle).

## 14. Update — 2026-12-07 afternoon iterations (after §10 was written)

Chronological, all deployed live via `deploymixer.sh` (mixer) / `deployproxy.sh` / `deployhal.sh`:

1. **TX destination SIFS0 → SIFS1 (mixer only).** User confirmed iPhone voice heard on the
   **A51 earpiece** with SIFS0 (local only). Changed `ABOX SPUS OUT2=SIFS1` in all 7
   `incall_music-*` playback paths (both mixer files). Result: RDMA2 `pcm_start` EINVAL
   (`incall_music-proxy_write_playback_buffer: failed to write … cannot prepare channel`),
   relay tore down every ~5 s.
2. **TX mux completion.** Stock topology (top of `mixer_paths.xml`): UAIF0=codec, UAIF1=None,
   UAIF2=speaker amp, UAIF4=loopback; `SIFS0`=playback mixer (sums OUT0–5 → UAIF0 SPK),
   `SIFS1`=Mux1, `SIFS2`=Mux2, each mux has a source-select control (`ABOX SIFS1` enum
   `SPUS OUT0..7`, default OUT7) and destination UAIFs (`route-sifs1-to-uaif1`:
   `UAIF1 SPK=SIFS1`). Verified enums with tinymix (`sifscheck.sh`): `ABOX SIFS1` was
   `>SPUS OUT7`, `ABOX UAIF1 SPK` was `>RESERVED`. **Fix:** all incall-music playback paths now
   also set `ABOX SIFS1=SPUS OUT2` and `ABOX UAIF1 SPK=SIFS1` (script `patchtx.py`, 7× per file).
   Result: D2p reaches RUNNING during calls; far-end audibility still **not** heard by user
   (“no sound”) — destination may still be wrong (UAIF1 internal?) or needs more controls.
3. **Stock incall-music design discovered in HAL source.** `adev_get_ausage_for_call()`
   (audio_hw.c ~271): when `adev->incallmusic_on`, the **call** ausage for both directions
   becomes `AUSAGE_INCALL_MUSIC`. So Samsung's feature replaces the whole call routing:
   playback routes via `incall_music-<device>`, capture via `incall_music-<device>-mic`.
   `incallmusic_on` is set in `out_write`/routing when an incall-music stream is active in CP
   call mode, cleared before call re-routing. This explains capture route name
   `incall_music-handset-mic` and why the mic died: the path existed (added in §8.9) but only
   set the tap controls.
4. **Mic controls added to `incall_music-*-mic` paths** (`patchmic.py`): every such path now also
   sets `ABOX NSRC1=UAIF0`, `ABOX SIFM1=WDMA` (mirrors stock `callrecord_uplink-handset-mic`).
   Note: regex missed `incall_music-bt-sco-headset-in` (no “mic” substring) — irrelevant for
   handset tests, fix if BT-SCO TX is ever needed. Deployed; HAL restarted cleanly.
5. **Live poll evidence** (`pollroute.sh`, 1 s poll during a call): NSRC0/NSRC1 **do** get routed
   (tinymix output without `>` prefix = UAIF4/UAIF0 selected) in active windows, D9c+D10c RUNNING
   simultaneously in some samples. But relay still cycles: “Call audio active” → teardown in
   ~1–5 s (worst observed ~1.1 s at 13:38:07→08.9). `primary_in` prepare EINVAL flaps at each
   (re)start (route race while `callrec_in`/`primary_in` share the single capture-route state in
   `adev_set_route` — skip condition is same-ausage+same-device, usage ping-pong RECORDING↔
   INCALL_MUSIC re-routes the shared path; see audio_hw.c ~1240–1317). AudioFlinger
   `read failed: framesRead=-61` accompanies flaps. This cycling is the leading explanation for
   “no sound” even in RUNNING windows (windows too short / IO threads erroring).
6. **Decisive TX-destination experiment prepared (pending user call):** EzCall app + component
   killed (`killallez.sh`: pidof `app.ezcall.android` + `ezcall_audio`, verified none remain);
   880 Hz stereo 48 kHz 6 s tone generated (`tone.wav`, python wave module) and pushed to
   `/data/local/tmp/tone.wav`. Protocol in §16. This isolates DSP routing from EzCall/HAL
   stream machinery: normal dialer call (stock routing), root tinypaly to D2 (`-D 0 -d 2`),
   far-end listener on 2nd phone reports per-config audibility.

Current device state at handoff moment: HAL/audioserver running new binaries; mixer files =
SIFS1+Mux1=OUT2+UAIF1=SIFS1 playback paths and mic-inclusive capture paths; module zip rebuilt
and pushed to `/sdcard/`; EzCall **stopped** (reopen/re-pair not needed — same fork APK stays
installed; relaunch app to restart relay); `tone.wav` on device; no call active.

## 15. Handoff — setup & rebuild from scratch

### 15.1 Windows side (EzCall fork APK + tooling)

- JDK 21 (Temurin): `RES\hal-src\jdk21-extract\jdk-21.0.13.1+2` (zip: `hal-src\jdk21-win.zip`).
- Android SDK: `RES\hal-src\android-sdk` (cmdline-tools `latest`, `platforms;android-36`,
  `build-tools;36.0.0`, `platform-tools`). Install pattern used:
  `sdkmanager.bat --sdk_root=... --licenses`, then packages. Network note: WSL downloads were
  throttled (~20 KB/s); Windows downloads were fast — prefer Windows for SDK/JDK.
- `EZcall-main\android\local.properties`: `sdk.dir=<workspace>/hal-src/android-sdk`.
- Build fork APK:
  ```powershell
  $env:JAVA_HOME="<workspace>\hal-src\jdk21-extract\jdk-21.0.13.1+2"
  $env:PATH="$env:JAVA_HOME\bin;$env:PATH"
  cd <workspace>\EZcall-main\android
  .\gradlew.bat :app:assembleDebug --no-daemon
  # APK: app\build\outputs\apk\debug\app-debug.apk
  adb uninstall app.ezcall.android   # debug signature differs from stock
  adb install app-debug.apk
  ```
- After (re)install: grant permissions, Bluetooth on, **Direct root** setup in EzCall
  (Magisk prompt → Allow forever), re-pair iPhone via QR (new install = new pairing).

### 15.2 WSL side (HAL/proxy builds)

- Distro `Ubuntu`, workdir `~/halbuild`; NDK r27c at `~/android-ndk-r27c`
  (`toolchains/llvm/prebuilt/linux-x86_64/bin/clang`, target `armv7a-linux-androideabi29`).
- Clone: `~/halbuild/src/exynos` (shallow; `git diff` shows every patch we made — review first).
- **Critical sync rule:** build scripts live in Windows `hal-src\build_*.sh` and are copied to
  WSL `~/` before each build (`cp /mnt/c/.../build_proxy.sh ~/build_proxy.sh`). Stale WSL copies
  caused a wrong-binary deploy once (§8.2). Generated headers: edits belong in Windows
  `hal-src\gen\*.h`; build scripts copy `gen/*.h` → `~/halbuild/build/gen/` on every run.
- Build order: proxy, then HAL (HAL links `$B/out/libaudioproxy.so`):
  ```bash
  bash ~/build_proxy.sh   # -> ~/halbuild/build/out/libaudioproxy.so
  bash ~/build_hal.sh     # -> ~/halbuild/build/out/audio.primary.exynos9611.so
  cp ~/halbuild/build/out/libaudioproxy.so ~/halbuild/build/out/audio.primary.exynos9611.so \
     <workspace>/hal-src/out/
  ```
- Pulled stock libs used for linking live in `~/halbuild/build/libs/` (tinyalsa, audioutils,
  audioroute_vendor, shim libs, etc.). Proxy build links `libshim_mixerparams.so` etc. — see
  `build_proxy.sh` for the full list. **Do not** add `-DSEC_AUDIO_PARAM_UPDATE` (§8.2).

### 15.3 Device deploy (Magisk module)

- Build zip: `python hal-src\make_hal_module.py` (reads `hal-src\out\*.so`,
  `audio_policy_v3.xml`, both patched mixer files; post-fs-data labels libs `vendor_file`,
  etc. files `vendor_configs_file` — do not change back to `vendor_lib_file`, §8.1).
- Install: `adb push ezcall-hal-patch.zip /sdcard/` →
  `su -c "magisk --install-module /sdcard/ezcall-hal-patch.zip"` → reboot → verify:
  `sh /data/local/tmp/checkhal4.sh` (exynos9611 maps=4, default=0), policy dump shows Telephony Tx,
  `killtest2.sh` prints `intercept=true`.
- Live iteration without full reinstall: push files to `/data/local/tmp/*_new.*`, then run
  `deployhal.sh` (HAL .so; kills HAL pid → init restarts), `deployproxy.sh` (proxy), or
  `deploymixer.sh` (both mixer XMLs). Copying a mapped .so fails ETXTBSY — always via these
  scripts. cp over the bind-mount source in `/data/adb/modules/ezcall-hal-patch/...` updates the
  mounted file and persists across reboot (module dir is the live source; zip is just packaging).
- Rollback at any time: Magisk → Modules → disable “EzCall PSTN Call Audio HAL Patch” → reboot
  (stock HAL/policy/mixer return; EzCall fork will report intercept=false / isolation warnings).

### 15.4 On-device helper scripts (`/data/local/tmp/`, sources in `hal-src\` where noted)

| Script | Purpose |
|---|---|
| `checkhal4.sh` | HAL pid + exynos9611/default map counts |
| `checkhal2.sh` / `checkhal3.sh` | Map dumps (older variants) |
| `checklabel.sh`, `xcheck.sh`, `labfix.sh` | SELinux label/xattr inspection & repair |
| `probe_pcm.sh` | All PCM states + fd owners of RUNNING PCMs |
| `livecheck.sh` | Mixer dump (NSRC0/1/2, SPUS OUT0/2, UAIF SPK, Audio Mode) + D9/D2 status. **Note:** fd section hardcodes stale pid 8918 — ignore that part |
| `activesnap.sh` | Poll until D9c RUNNING, then dump NSRC0/1/2, OUT2, SIFM0 |
| `pollroute.sh` | 24×1 s poll of NSRC0/NSRC1 selection + D9/D10 states |
| `exp_mixerkey.sh` | Mixer key controls (needs audioserver ctx; fails under Enforcing — prefer `livecheck.sh`) |
| `test_intercept2.sh` | Launch EzCall component harness, prints `Ready … intercept=` (needs port 45678 free) |
| `killtest2.sh` | Kill `ezcall_audio` by `pidof`, then run intercept test |
| `killallez.sh` | Kill EzCall app + component (for dialer-call experiments) |
| `deployhal.sh` / `deployproxy.sh` / `deploymixer.sh` | Live-deploy .so/mixer files (kill HAL → copy → init restarts it → restart audioserver) |
| `d9grid.sh`, `d9reserved.sh` | D9c config grid / RESERVED-route experiments (stop services, tinycap tests, restart) |
| `sifscheck.sh` | Dump `ABOX SIFS1/SIFS2`, `UAIF1/2 SPK` enums |
| `txgrid.sh <A\|B\|C\|D>` | Set TX-destination config + play `tone.wav` on D2 (see §16; prefer preset-before-call, §17) |
| `playtone.sh` | Play tone on D2 only (no mixer changes) |
| `presetA.sh` | Preset config A controls at idle (OUT2=SIFS1, Mux1=OUT2, UAIF1=SIFS1) |
| `restoremix.sh` | Restore mixer defaults after tone tests |
| `probe_abox_enums.sh` | Dump ABOX SPUS/SIFS/UAIF/NSRC/RSRC/SIFM/Mode/VSS enums |
| `probe_out3.sh` / `probe_play.sh` / `test_sifs1_loop.sh` | Idle `SPUS OUT3` / `D2` vs `D3` `tinyplay` / `SIFS1->NSRC0->D9c` probes |
| `killallez.sh` | Kill EzCall app+component by pidof (app may respawn — use `pm disable-user` to keep it down) |
| `devkill.sh`, `fixlabel.sh`, `nscheck*.sh`, `shim*.sh`, `findinit*.sh`, `enumcheck*.sh`, `pcmcheck.sh`, `routecheck*.sh`, `hdrcheck.sh`, `tabcheck.sh`, `incallgrep.sh` | One-off diagnostics from §8 (kept for reference; several reference stale pids/paths) |

Local (Windows/WSL) helper scripts in `hal-src\`: `fixboard.py` (board-info patch),
`genusages.py` (gen `audio_usages.h` generation), `patchtx.py` (SIFS1 mux controls),
`patchmic.py` (mic controls in incall_music-*-mic paths), `patch_rx_guard.py` (capture-route guard in `audio_hw.c`), `make_hal_module.py`.

### 15.5 Shell/quoting traps (learned the hard way)

- PowerShell mangles `$(...)`, `|` and `$vars` inside `adb shell 'su -c "..."'`. **Always push a
  script file and run `sh /data/local/tmp/<script>.sh`** for anything non-trivial. Inline
  `su -c "cd /data/local/tmp; ./tinymix ..."` also fails (“inaccessible or not found”) — script
  files work. `su -Z u:r:audioserver:s0 -c "sh …"` fails under Enforcing (exec denied) — plain
  `su` (magisk context) can read mixers/PCM status fine.
- `pkill -x ezcall_audio` never matches (comm is `main`). Use `pidof ezcall_audio` / `pidof app.ezcall.android` + `kill -9`.
- `setprop ctl.stop vendor.audio-hal` often fails (“Failed to set property”); `ctl.restart` usually
  works. Killing the HAL pid (`kill -9`) is the reliable restart path (init restarts it, some backoff).
- WSL invocation: `wsl -d Ubuntu -- bash -c '…'` — avoid `$vars`/`|`/`$(...)` inside; use script files under `/mnt/c/…/hal-src/` executed by path.
- `dmesg` needs proper context; audit lines also appear in logcat (`audio.service` tag) — prefer logcat.

## 16. Pending decisive experiment — TX DSP destination grid (resume here)

State when paused: EzCall killed on device; `tone.wav` (880 Hz, 48 kHz stereo, 6 s) at
`/data/local/tmp/tone.wav`; HAL/audioserver running current module; no call active.

Protocol:
1. User places a **normal call from the A51 dialer** (not EzCall) to the 2nd phone, answers,
   keeps 2nd phone at ear (far-end listener). A51 stays on earpiece route.
2. For each routing below: set controls with tinymix (script file, as root), then
   `timeout 8 tinypaly -D 0 -d 2 /data/local/tmp/tone.wav`, user reports
   **far-end (2nd phone) heard? / A51 earpiece heard?** per config:
   - A (current EzCall route): `SPUS OUT2=SIFS1`, `SIFS1=SPUS OUT2`, `UAIF1 SPK=SIFS1`
   - B: `SPUS OUT2=SIFS2`, `SIFS2=SPUS OUT2`, `UAIF1 SPK=SIFS2`
   - C: `SPUS OUT2=SIFS1`, `SIFS1=SPUS OUT2`, `UAIF2 SPK=SIFS1` (UAIF1 back to RESERVED)
   - D (control): `SPUS OUT2=SIFS0` (expected local-earpiece only; validates listener setup)
   Between configs, restore defaults not needed beyond the listed controls (each test sets all
   three). Note: with EzCall killed/stock routing, `ABOX Audio Mode` must be IN_CALL (auto during call).
3. Winning destination → put into `incall_music-*` paths (`patchtx.py` pattern), redeploy mixer,
   relaunch EzCall (open app; pairing persists), full 2-way call test. If **none** reach the far
   end: TX must enter via a different mechanism — investigate (a) `gain-incall_music-*` paths and
   any `ABOX … INCall …` controls (grep stock mixer file + kernel ABOX driver docs in clone),
   (b) UAIF1 rate/channel/mode controls (`ABOX UAIF1 rate/channel/width` defaults exist),
   (c) HAL-side mixing into the CP uplink path (original plan §5 fallback), (d) whether DSP
   firmware requires an "incall music" enable control beyond routing (search
   `incallmusic` in proxy/HAL for `proxy_set_mixer_value` calls we haven't wired).

## 17. Update — tone-grid execution & pause state (resume here)

### 17.1 What happened during the §16 experiment

Setup done: EzCall app+component killed; because the app auto-respawns (sticky service),
`pm disable-user --user 0 app.ezcall.android` was used for the test (remember to re-enable, §17.3).
`txgrid.sh` (per-config tinymix + `tinyplay -D 0 -d 2 tone.wav`) and `playtone.sh` (tone only)
were pushed; `tone.wav` = 880 Hz sine, 48 kHz stereo, 6 s (`/data/local/tmp/tone.wav`).
Note: system load average reads ~16 constantly on this kernel even at idle (776% idle in top) — ignore it.

- **Attempt 1 (live reconfig mid-call):** configs A→B→C→D played in sequence (~20 s apart).
  A played cleanly; B/C/D printed `Error playing sample` then recovered (`Playing sample… Draining`).
  User reported: “In call suddenly a51 signal dropped and call ended”, then clarified:
  **“after first noise like beep call dropped”** — i.e. during/after config A a beep/noise was
  audible (side not confirmed) and the call dropped. Live mixer reconfiguration during a CP call
  may itself drop the call; signal state showed SIM1 out-of-service, SIM2 (Irancell) in-service.
  Defaults were restored with `restoremix.sh` (OUT2=SIFS0, SIFS1 mux=OUT7, SIFS2 mux=OUT0,
  UAIF1/UAIF2 SPK=RESERVED — verified via tinymix).
- **Attempt 2 (preset-before-call):** config A preset at idle (`presetA.sh`, verified values),
  user placed a fresh dialer call on SIM2, then tone played with **no mid-call mixer changes**
  (`playtone.sh`; D2p closed→closed around play, tinyplay printed `Error playing sample` then played).
  User reported: **“some bad noises coming from a51”** — noise audible on the A51 side;
  **2nd-phone (far-end) audibility was NOT confirmed** and the user then paused the work
  (“nothing just about the journey”) without answering the clarifying questions
  (far-end heard? earpiece? call still up?).
- Interpretation for next dev (hypotheses, unverified):
  (a) Config A tone reaches modem TX and returns via network echo/sidetone → A51 earpiece noise,
      meaning A **is** the correct destination and far end likely heard it distorted/loud.
  (b) Tone merely leaks SIFS1→earpiece internally (playback mux), far end hears nothing.
  Distinguish by repeating attempt 2 and explicitly asking the far-end listener “did you hear a beep?”,
  ideally with tone gain lowered (regenerate `tone.wav` at ~25% amplitude) and A51 earpiece covered/away.
  Also try playing tone at lower volume to avoid call-drop/distortion, and config B/C/D with
  preset-before-call method (one config per call, report after each).

### 17.2 Code-path facts gathered while testing (for next dev)

- No extra incall-music mixer controls are set by proxy/HAL code beyond mixer paths
  (`grep -i incall` over clone proxy+HAL: only stream-type/usage selection and
  `incallmusic_on` bookkeeping; `proxy_set_mixer_value*` calls are for A2DP/SIFS0-switch/UAIF0
  rate-width-channel etc.). If a DSP enable control is required, it would be a mixer-path ctl
  (search stock mixer file for `INCall`/`UAIF1` controls) or firmware-side.
- `ABOX SIFS0` is **not** a valid control (mixer, invalid query); `ABOX SIFS1`/`SIFS2` are mux
  selects (`SPUS OUT0..7`, defaults OUT7/OUT0). `UAIF1 SPK`/`UAIF2 SPK` default RESERVED.
- `adev_get_ausage_for_call()` returns `AUSAGE_INCALL_MUSIC` when `incallmusic_on` (both directions);
  `adev_set_route` capture -3 branch skips re-route only on same ausage+device — different usages
  re-route the single shared capture path (ping-pong when `primary_in` + `callrec_in` coexist).

### 17.3 Restore device to normal EzCall use (do this first when resuming or if handing back)

```sh
pm enable app.ezcall.android          # was disabled-user for tone test
sh /data/local/tmp/restoremix.sh      # mixer defaults (OUT2=SIFS0, muxes default, UAIF1/2 RESERVED)
# then launch EzCall app normally; pairing persists (fork APK still installed)
# verify: sh /data/local/tmp/killtest2.sh  -> intercept=true (if module still loaded)
```

RX remaining work (after TX destination known): stop relay cycling — likely the shared
capture-route state (`adev_set_route` -3 branch, audio_hw.c ~1240–1317) ping-ponging between
`primary_in` (RECORDING) and `callrec_in` (INCALL_MUSIC/DOWNLINK) on the same device
“handset-mic”. Options: (a) always re-apply route for INCALL_MUSIC/DOWNLINK capture (skip only
when ausage+device both match *and* path already applied by same stream type), (b) in proxy
`proxy_set_route`, don't unapply the other capture usage's path (NSRC0/NSRC1 controls are
independent — additive application), (c) check `adev_get_ausage_from_stream` /
`adev_get_capture_ausage` for why primary_in sometimes routes as INCALL_MUSIC vs RECORDING.
Verify with `pollroute.sh` (NSRC0/NSRC1 stable while both D9+D10 RUNNING) + relay staying active
>30 s, then iPhone audibility of far-end speech (opus decode path is exercised — CCodec opus
48 kHz mono seen in logs).

## 18. Update — code & mixer audit, RX guard patched (unbuilt), TX test refined

### 18.1 Key findings from inspecting on-device scripts, ABOX controls, and HAL/EzCall source

1. **Dec 6 `SIFS1 -> NSRC1` test was invalid (`/data/local/tmp/exp_proxy2.sh`):**
   - `exp_proxy2.sh` set `ABOX SIFS1 = "SPUS OUT2"` and `ABOX NSRC1 = SIFS1`, **without**
     setting `ABOX SPUS OUT2 = SIFS1`. `OUT2` stayed on `SIFS0` (local earpiece), so `SIFS1` had
     zero input and `NSRC1` captured silence.
   - Because stock `route-cp-tx` (`incall_nb-handset-mic`) is literally `ABOX NSRC1=UAIF0` +
     `ABOX SIFM1=WDMA` (`WDMA2` = `pcmC0D10c`, `baseband_capture_link="10"`), routing
     `SPUS OUTn=SIFS1` → `ABOX SIFS1=SPUS OUTn` → `ABOX NSRC1=SIFS1` has **never actually been
     tested** and directly replaces the mic feed into `D10c` without touching `SIFS0` (earpiece).
2. **Additional ABOX TX control & free RDMA discovered:**
   - `probe_abox_enums.sh` confirmed `ABOX UAIF4 SPK` exists with values
     `>RESERVED SIFS0 SIFS1 SIFS2 ... SIFMS` (`UAIF4` is the modem loopback bus used by
     `NSRC2=UAIF4` for RX).
   - `hal-src/gen/audio_pcm.h` maps **both** `FAST_PLAYBACK_DEVICE` and `LOW_PLAYBACK_DEVICE`
     to `2` (`pcmC0D2p`), explaining why `tinyplay -D 0 -d 2` collides with Android UI/dialer
     sounds (`Error playing sample`). `RDMA3` (`pcmC0D3p`, `JAM_PLAYBACK_DEVICE=3`) is unused
     by Android and `ABOX SPUS OUT3` supports `SIFS1 >SIFS0 SIFS2` (`probe_out3.sh`), while
     `ABOX SIFS1`/`SIFS2` accept `SPUS OUT3`.
   - At idle (`UAIF0 SPK=RESERVED`), `tinyplay` on D2/D3 stalls (`Error playing sample`, `timeout`
     exit 124) and `test_sifs1_loop.sh` (`D2->SIFS1->NSRC0->D9c`) captures 0 frames because ABOX
     clocks/sinks are inactive; TX routing tests must be run during a live call.
3. **RX / relay cycling root cause confirmed in `CallAudioServer.kt` + `audio_hw.c`:**
   - `CallAudioServer.kt` (`openUplinkMonitor`, line 668) opens `AudioSource.VOICE_UPLINK` ~1.5 s
     after activation; any `ASTREAM_CAPTURE_PRIMARY` (`AUSAGE_RECORDING`) call to
     `adev_set_route` branch `-3` (`audio_hw.c:1245-1280`) re-routes `recording-mic`
     (`NSRC0=UAIF0`, `NSRC1=RESERVED`), blowing away `incall_music-handset-mic`
     (`NSRC0=UAIF4`, `NSRC1=UAIF0`).
   - Also, `update_call_stream()` (`audio_hw.c:892-925`) stops `callrec_in` (`D9c`) and calls
     `proxy_stop_voice_call()` whenever `incallmusic_on` flips on `out_standby`.

### 18.2 Code change made (NOT yet built or deployed)

- Applied `hal-src/patch_rx_guard.py` to WSL
  `~/halbuild/src/exynos/libaudio/audiohal/audio_hw.c`: in `adev_set_route` branch `-3`, when
  `isCPCallMode(adev) && is_usage_CPCall(adev->active_capture_ausage) && !is_usage_CPCall(new_capture_ausage)`,
  skip re-routing and keep `active_capture_ausage/device/modifier` intact.
- **Not yet compiled or pushed:** `hal-src/out/*.so` and device `/vendor/lib/...` still have the
  previous build. Also `out_write` duplicate-thread `EBUSY` log spam (§8) was left untouched.

### 18.3 Resume checklist

1. **Rebuild & deploy the RX guard** (optional before TX test, required before full EzCall test):
   - Copy `hal-src/build_proxy.sh` & `build_hal.sh` to WSL `~/`, run both, copy `.so` outputs to
     `hal-src/out/`, push `audio.primary.exynos9611.so` to `/data/local/tmp/audiohal_new.so`, run
     `deployhal.sh`.
2. **Run clean TX destination test during a dialer call** (use **`D3` / `-d 3`** and a soft ~15–20%
   amplitude tone instead of full-scale `tone.wav` on `D2`, preset before call or one config per
   call, 2nd phone listening):
   - **N1 (top candidate — untested with OUT set):** `ABOX SPUS OUT3=SIFS1`, `ABOX SIFS1=SPUS OUT3`,
     `ABOX NSRC1=SIFS1` (into `WDMA2`/`D10c` CP TX).
   - **U4:** `ABOX SPUS OUT3=SIFS1`, `ABOX SIFS1=SPUS OUT3`, `ABOX UAIF4 SPK=SIFS1`.
   - **B / C from §16 (via D3 + soft tone):** `SPUS OUT3=SIFS2` → `SIFS2=SPUS OUT3` →
     `UAIF1 SPK=SIFS2`, and `SPUS OUT3=SIFS1` → `SIFS1=SPUS OUT3` → `UAIF2 SPK=SIFS1`.
   - Note: if `N1` works, consider switching `INCALL_MUSIC_PLAYBACK_DEVICE` from `2` to `3`
     (`hal-src/gen/audio_pcm.h`) and updating `incall_music-*` mixer paths to `SPUS OUT3` +
     `NSRC1=SIFS1` (and keeping `NSRC1=SIFS1` in `incall_music-*-mic` so capture routing doesn't
     revert `NSRC1` back to `UAIF0`). If none reach far end, proceed to HAL-side mixing into the
     CP uplink path (§16.3(c) / `HAL_PATCH_PLAN.md` Option 3b).
3. **Restore after testing:** `pm enable app.ezcall.android` + `sh /data/local/tmp/restoremix.sh`.

---

## 19. Final breakthrough & verified working 2-way solution (2026-12-08)

### Root causes discovered & fixed
1. **Stock `mixer_paths.xml` hardware blueprint (`call_forwarding_primary` + `incall_nb-bt-sco-headset-in`):**
   - Confirmed `NSRC1 -> SIFM1=WDMA` (`WDMA2` / `pcmC0D10c`) is the CP uplink input and that `SIFS2` requires a dummy UAIF sink (`ABOX UAIF3 SPK = SIFS2`) so ABOX DAPM clocks `RDMA -> SIFS2 -> NSRC1` without leaking to the local earpiece.
   - Proved bit-exact silent loopback at idle (`rms=4170.0, peak=5898`, 880.0 Hz) and full 5-second far-end tone audibility via `RDMA1` (`pcmC0D1p`, `-p 960 -n 4`) → `ABOX SPUS OUT1=SIFS2` → `ABOX SIFS2="SPUS OUT1"` → `ABOX UAIF3 SPK=SIFS2` → `ABOX NSRC1=SIFS2` → `ABOX SIFM1=WDMA`.
2. **HAL segfault (`disable_loop_pcmnode -> pcm_stop(bad_pcm)`):**
   - `PRIMARY_CAPTURE_DEVICE` had been set to `10` (colliding with `VTX_CAPTURE_DEVICE=10`), causing `voice_tx_start` to fail `pcm_open`, return `&bad_pcm` (`ops == NULL`), and segfault in `pcm_stop+8`.
   - Fixed: restored `PRIMARY_CAPTURE_DEVICE=9` in `hal-src/gen/audio_pcm.h` and guarded `disable_loop_pcmnode()` with `if (pcm_is_ready(node))` (`hal-src/patch_proxy_crash.py`).
3. **Stock `pcm_config_*` alignment (`pcmC0D4p` `Broken pipe`):**
   - Extracted exact `pcm_config_*` structs from stock `~/halbuild/build/libs/libaudioproxy.so`: `voicerx_playback` and `voicetx_capture` are `48000 Hz, 2 ch, period_size=480, period_count=4, start_threshold=480, stop_threshold=UINT_MAX`; playback streams (`primary`, `deep`, `incall_music`) are `48000 Hz, 2 ch, period_size=960, period_count=4, start_threshold=3840, stop_threshold=3840`.
4. **Calliope ABOX DSP crash (`os error 3` / `Transaction timeout`):**
   - Android's APM `AudioIn` call-patch threads opened `primary_in` (`WDMA1` / `D9c`) during `IN_CALL` while `NSRC0=RESERVED`, crashing the ABOX DSP 2 s into calls.
   - Fixed in `audio_hw.c` `in_read()` (`hal-src/patch_inread_guard.py`): `ASTREAM_CAPTURE_PRIMARY` returns silence during `isCPCallMode(adev)` without opening `WDMA1`, keeping `D9c` dedicated to `ASTREAM_CAPTURE_CALL`.
5. **Dual `incall_music` stream contention & route-switch recovery:**
   - Added standby/EBUSY guards (`hal-src/patch_incall_stability.py`), an all-zero silence guard in `out_write()` (`hal-src/patch_incall_silence_guard.py`) so Android's silent mic→TX patch cannot steal `D1p` from EzCall's voice stream, and auto-reopen on `pcm_write` error in `audio_proxy.c` (`hal-src/patch_tx_unmute_reopen.py`).
6. **RIL TX mute suppression (`SecRilSetTxMute`):**
   - EzCall calls `setMicMute(1)` to silence the A51 mic, which forwarded to `SecRilSetTxMute(true)` and muted the entire cellular modem uplink.
   - Fixed in `audio_hw.c` (`hal-src/patch_tx_unmute_reopen.py`): while `adev->incallmusic_on` is true (physical mic `UAIF0` is already disconnected by `NSRC1=SIFS2`), RIL TX stays unmuted while `adev->mic_mute` still reports `true` to Android.
7. **Mixer paths (`hal-src/patch_mixer_d1_s2.py`):**
   - Updated all `incall_music-*` playback and capture paths in both `patched_mixer_paths.xml` and `patched_mixer_paths_ti.xml` to route `OUT1 -> SIFS2 -> UAIF3 SPK -> NSRC1` (TX) and `NSRC0=UAIF4` (RX), plus top-level defaults for `ABOX SIFS2` and `ABOX UAIF3 SPK` so `audio_route` cleanly resets them on call end.

### Final verified state
- Live 2-way EzCall PSTN call verified: **far end hears iPhone clearly, iPhone hears far end clearly, zero A51 earpiece leak, zero relay cycling, zero HAL/proxy/ABOX errors** across >90 s including screen off/on.
- Active call PCMs: `pcm1p` (TX), `pcm4p` (CP RX), `pcm9c` (RX downlink), `pcm10c` (CP TX), `pcm11c` (CP Ref) all `RUNNING`.
- Module zip rebuilt and pushed to `/sdcard/ezcall-hal-patch.zip`, matching live `/data/adb/modules/ezcall-hal-patch/` files byte-for-byte with proper SELinux contexts (`vendor_file` / `vendor_configs_file`).
- Rollback remains reversible via Magisk → Modules → disable "EzCall PSTN Call Audio HAL Patch" → reboot.
