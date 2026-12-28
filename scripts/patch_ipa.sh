#!/usr/bin/env bash
# Uso: scripts/patch_ipa.sh <BrawlStars.ipa> <BSDodge.dylib> [salida.ipa]
# WSL2 / macOS. Necesita: python3, unzip, zip y ldid (ldid viene con Theos).
set -euo pipefail

if [ "${1:-}" = "" ] || [ "${2:-}" = "" ]; then
  echo "uso: $0 <BrawlStars.ipa> <BSDodge.dylib> [salida.ipa]"
  exit 1
fi
IPA="$1"
DYLIB="$2"
OUT="${3:-BSDodge-patched.ipa}"

HERE="$(cd "$(dirname "$0")" && pwd)"
LDID="${LDID:-$(command -v ldid || true)}"
[ -n "$LDID" ] || LDID="$HOME/theos/bin/ldid"
[ -x "$LDID" ] || { echo "No encontré ldid (corré scripts/wsl_setup.sh)"; exit 1; }
[ -f "$IPA" ] || { echo "No existe el IPA: $IPA"; exit 1; }
[ -f "$DYLIB" ] || { echo "No existe la dylib: $DYLIB"; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
unzip -q "$IPA" -d "$WORK"
APP="$(find "$WORK/Payload" -maxdepth 1 -name '*.app' | head -n 1)"
[ -n "$APP" ] || { echo "El IPA no tiene Payload/*.app"; exit 1; }

EXE="$(python3 -c 'import plistlib,sys; print(plistlib.load(open(sys.argv[1],"rb"))["CFBundleExecutable"])' "$APP/Info.plist")"
BIN="$APP/$EXE"
echo "App: $(basename "$APP") · ejecutable: $EXE"

"$LDID" -e "$BIN" > "$WORK/ents.plist" 2>/dev/null || true
python3 "$HERE/inject_dylib.py" "$BIN" "@executable_path/BSDodge.dylib"
cp "$DYLIB" "$APP/BSDodge.dylib"
if [ -s "$WORK/ents.plist" ] && grep -q '<plist' "$WORK/ents.plist" 2>/dev/null; then
  "$LDID" "-S$WORK/ents.plist" "$BIN"
else
  "$LDID" -S "$BIN"
fi
"$LDID" -S "$APP/BSDodge.dylib"

mkdir -p "$(dirname "$OUT")"
OUT_ABS="$(cd "$(dirname "$OUT")" && pwd)/$(basename "$OUT")"
(cd "$WORK" && zip -qry "$OUT_ABS" Payload)
echo "Listo: $OUT_ABS  -> abrilo con TrollStore"
