#!/system/bin/sh
TINYMIX=$(command -v tinymix 2>/dev/null || echo /data/local/tmp/tinymix)
if [ ! -x "$TINYMIX" ]; then
  echo "ERROR: tinymix not found in PATH or /data/local/tmp/tinymix"
  exit 1
fi
"$TINYMIX" "ABOX SPUS OUT1" "SIFS0"
"$TINYMIX" "ABOX SIFS2" "SPUS OUT0"
"$TINYMIX" "ABOX UAIF3 SPK" "RESERVED"
"$TINYMIX" "ABOX NSRC0" "RESERVED"
"$TINYMIX" "ABOX NSRC1" "RESERVED"
"$TINYMIX" "ABOX SIFM0" "WDMA"
"$TINYMIX" "ABOX SIFM1" "WDMA"
echo "== restored =="
for c in "ABOX SPUS OUT1" "ABOX SIFS2" "ABOX UAIF3 SPK" "ABOX NSRC0" "ABOX NSRC1"; do
  "$TINYMIX" "$c"
done
