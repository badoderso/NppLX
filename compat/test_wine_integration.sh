#!/usr/bin/env bash
# Full isolated Wine integration test. Downloads the pinned official portable ZIP.
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
for command in wine python3 curl unzip xvfb-run xdotool ffmpeg tesseract; do
  command -v "$command" > /dev/null 2>&1 \
    || { printf 'FAIL required integration command missing: %s\n' "$command" >&2; exit 1; }
done
export PYTHONDONTWRITEBYTECODE=1
python3 "$HERE/test_compat.py"
bash -n "$HERE/install-notepadpp-wine.sh"

ARTIFACTS="${NPPLX_WINE_TEST_ARTIFACTS:-}"
if [ -n "$ARTIFACTS" ]; then
  mkdir -p -- "$ARTIFACTS"
  ARTIFACTS="$(cd "$ARTIFACTS" && pwd -P)"
  WORK="$ARTIFACTS"
  ROOT="$ARTIFACTS/root"
else
  WORK="$(mktemp -d /tmp/npplx-wine-test-XXXXXX)"
  ROOT="$WORK/root"
fi
case "$ROOT" in
  /tmp/npplx-wine-*) ;;
  *) printf 'FAIL refusing unsafe test root: %s\n' "$ROOT" >&2; exit 1 ;;
esac
cleanup() {
  if [ -d "$ROOT/prefix" ]; then
    WINEPREFIX="$ROOT/prefix" wineboot -k > /dev/null 2>&1 || true
  fi
  if [ -z "$ARTIFACTS" ]; then rm -rf -- "$WORK"; fi
}
trap cleanup EXIT
rm -rf -- "$ROOT"

NPPLX_WINE_ROOT="$ROOT" bash "$HERE/install-notepadpp-wine.sh" > "$WORK/install.log" 2>&1
NPPLX_WINE_ROOT="$ROOT" python3 "$HERE/npplx-notepadpp.py" version > "$WORK/version.log"
grep -q 'Notepad++ portable 8.9.9.1' "$WORK/version.log"
for dll in mimeTools/mimeTools.dll NppConverter/NppConverter.dll NppExport/NppExport.dll; do
  [ -f "$ROOT/app/plugins/$dll" ] || { printf 'FAIL bundled DLL missing: %s\n' "$dll" >&2; exit 1; }
done

export NPPLX_WINE_ROOT="$ROOT"
export NPPLX_WINE_TEST_WORK="$WORK"
export NPPLX_WINE_TEST_LAUNCHER="$HERE/npplx-notepadpp.py"
# The inner bash intentionally expands the exported variables at execution time.
# shellcheck disable=SC2016
timeout 90s xvfb-run -a -s '-screen 0 1280x800x24' bash -c '
  set -euo pipefail
  python3 "$NPPLX_WINE_TEST_LAUNCHER" launch > "$NPPLX_WINE_TEST_WORK/launch.log"
  window=""
  for _ in {1..30}; do
    window=$(xdotool search --onlyvisible --name "Notepad" 2>/dev/null | head -n 1 || true)
    [ -n "$window" ] && break
    sleep 1
  done
  [ -n "$window" ] || { echo "Notepad++ window did not appear" >&2; exit 1; }
  xdotool getwindowname "$window" > "$NPPLX_WINE_TEST_WORK/window.txt"
  xdotool getwindowgeometry "$window" >> "$NPPLX_WINE_TEST_WORK/window.txt"
  ffmpeg -loglevel error -f x11grab -video_size 1280x800 -i "$DISPLAY" \
    -frames:v 1 -y "$NPPLX_WINE_TEST_WORK/initial.png"
  xdotool key alt+p
  sleep 2
  ffmpeg -loglevel error -f x11grab -video_size 1280x800 -i "$DISPLAY" \
    -frames:v 1 -y "$NPPLX_WINE_TEST_WORK/plugins.png"
  xdotool key Escape
  wineboot -k > /dev/null 2>&1 || true
'
tesseract "$WORK/plugins.png" "$WORK/plugins-ocr" > /dev/null 2>&1
grep -q 'Converter' "$WORK/plugins-ocr.txt"
grep -q 'NppExport' "$WORK/plugins-ocr.txt"
# The highlighted MIME Tools row needs a tighter crop for reliable OCR.
ffmpeg -loglevel error -i "$WORK/plugins.png" \
  -vf 'crop=160:30:450:48,scale=960:180:flags=lanczos,format=gray' \
  -frames:v 1 -y "$WORK/plugins-mime.png"
tesseract "$WORK/plugins-mime.png" "$WORK/plugins-mime-ocr" --psm 6 > /dev/null 2>&1
grep -Eq 'MIME[[:space:]]*Tools' "$WORK/plugins-mime-ocr.txt"
printf 'PASS: portable Notepad++ and original DLL plugins run under Wine.\n'
printf 'Evidence: %s\n' "$WORK"
