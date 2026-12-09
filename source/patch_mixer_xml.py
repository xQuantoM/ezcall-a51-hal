#!/usr/bin/env python3
"""Generate vendor/etc/mixer_paths*.xml from source/stock/stock_mixer_paths*.xml."""
import pathlib
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parent.parent
STOCK = ROOT / "source" / "stock"
OUT = ROOT / "vendor" / "etc"

INIT_ANCHOR = '\t<ctl name="ABOX UAIF2 SPK" value="RESERVED" />\n'
INIT_REPLACEMENT = (
    '\t<ctl name="ABOX UAIF2 SPK" value="RESERVED" />\n'
    '\t<ctl name="ABOX SIFS2" value="SPUS OUT0" />\n'
    '\t<ctl name="ABOX UAIF3 SPK" value="RESERVED" />\n'
)

EZCALL_PATHS = """
    <!-- EzCall PSTN interception: shared ABOX uplink (RDMA1 -> SIFS2 -> UAIF3/NSRC1 -> WDMA2) and downlink (UAIF4 -> NSRC0 -> WDMA1) sub-paths -->
    <path name="ezcall-uplink-sifs2">
        <ctl name="ABOX SPUS OUT1" value="SIFS2" />
        <ctl name="ABOX SIFS2" value="SPUS OUT1" />
        <ctl name="ABOX UAIF3 SPK" value="SIFS2" />
        <ctl name="ABOX NSRC1" value="SIFS2" />
        <ctl name="ABOX SIFM1" value="WDMA" />
    </path>
    <path name="ezcall-downlink-uaif4">
        <ctl name="ABOX NSRC0" value="UAIF4" />
        <ctl name="ABOX SIFM0" value="WDMA" />
    </path>

    <!-- incall_music playback paths: use incall-hearing-aid (ABOX RDMA4/WDMA3 clocks ON,
         physical earpiece/speaker/headphone amps OFF) so RIL RX can stay at 1.0 with zero local leak -->
    <path name="incall_music-handset">
        <path name="incall-hearing-aid" />
        <path name="ezcall-uplink-sifs2" />
        <ctl name="ABOX Sound Type" value="VOICE" />
    </path>
    <path name="incall_music-speaker">
        <path name="incall-hearing-aid" />
        <path name="ezcall-uplink-sifs2" />
        <ctl name="ABOX Sound Type" value="VOICE" />
    </path>
    <path name="incall_music-dual-speaker">
        <path name="incall-hearing-aid" />
        <path name="ezcall-uplink-sifs2" />
        <ctl name="ABOX Sound Type" value="VOICE" />
    </path>
    <path name="incall_music-headset">
        <path name="incall-hearing-aid" />
        <path name="ezcall-uplink-sifs2" />
        <ctl name="ABOX Sound Type" value="VOICE" />
    </path>
    <path name="incall_music-headphone">
        <path name="incall-hearing-aid" />
        <path name="ezcall-uplink-sifs2" />
        <ctl name="ABOX Sound Type" value="VOICE" />
    </path>
    <path name="incall_music-lineout">
        <path name="incall-hearing-aid" />
        <path name="ezcall-uplink-sifs2" />
        <ctl name="ABOX Sound Type" value="VOICE" />
    </path>
    <path name="incall_music-bt-sco-headset">
        <path name="incall-hearing-aid" />
        <path name="ezcall-uplink-sifs2" />
        <ctl name="ABOX Sound Type" value="VOICE" />
    </path>
    <path name="incall_music-usb-headset">
        <path name="incall-hearing-aid" />
        <path name="ezcall-uplink-sifs2" />
        <ctl name="ABOX Sound Type" value="VOICE" />
    </path>
    <path name="incall_music-hearing-aid">
        <path name="incall-hearing-aid" />
        <path name="ezcall-uplink-sifs2" />
        <ctl name="ABOX Sound Type" value="VOICE" />
    </path>

    <!-- incall_music capture paths (downlink tap + preserve uplink SIFS2 injection) -->
    <path name="incall_music-mic">
        <path name="ezcall-downlink-uaif4" />
        <path name="ezcall-uplink-sifs2" />
    </path>
    <path name="incall_music-handset-mic">
        <path name="ezcall-downlink-uaif4" />
        <path name="ezcall-uplink-sifs2" />
    </path>
    <path name="incall_music-speaker-mic">
        <path name="ezcall-downlink-uaif4" />
        <path name="ezcall-uplink-sifs2" />
    </path>
    <path name="incall_music-headset-mic">
        <path name="ezcall-downlink-uaif4" />
        <path name="ezcall-uplink-sifs2" />
    </path>
    <path name="incall_music-headphone-mic">
        <path name="ezcall-downlink-uaif4" />
        <path name="ezcall-uplink-sifs2" />
    </path>
    <path name="incall_music-lineout-mic">
        <path name="ezcall-downlink-uaif4" />
        <path name="ezcall-uplink-sifs2" />
    </path>
    <path name="incall_music-bt-sco-headset-in">
        <path name="ezcall-downlink-uaif4" />
        <path name="ezcall-uplink-sifs2" />
    </path>
    <path name="incall_music-bt-sco-nrec-headset-in">
        <path name="ezcall-downlink-uaif4" />
        <path name="ezcall-uplink-sifs2" />
    </path>
    <path name="incall_music-usb-headset-mic">
        <path name="ezcall-downlink-uaif4" />
        <path name="ezcall-uplink-sifs2" />
    </path>
    <path name="incall_music-2nd-mic">
        <path name="ezcall-downlink-uaif4" />
        <path name="ezcall-uplink-sifs2" />
    </path>
</mixer>
"""


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    for stock_name, out_name in [
        ("stock_mixer_paths.xml", "mixer_paths.xml"),
        ("stock_mixer_paths_ti.xml", "mixer_paths_ti.xml"),
    ]:
        txt = (STOCK / stock_name).read_text(encoding="utf-8")
        if txt.count(INIT_ANCHOR) != 1:
            raise RuntimeError(f"{stock_name}: init anchor not found uniquely")
        txt = txt.replace(INIT_ANCHOR, INIT_REPLACEMENT, 1)
        idx = txt.rfind("</mixer>")
        if idx == -1:
            raise RuntimeError(f"{stock_name}: missing </mixer>")
        txt = txt[:idx] + EZCALL_PATHS
        ET.fromstring(txt)
        dst = OUT / out_name
        dst.write_text(txt, encoding="utf-8", newline="\n")
        print(f"WROTE {dst} ({len(txt)} bytes)")


if __name__ == "__main__":
    main()
