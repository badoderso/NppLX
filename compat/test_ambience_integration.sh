#!/usr/bin/env bash
# Real NppAmbience render test with the pinned local Wine Staging runtime.
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
for command in python3 curl dpkg-deb xvfb-run xdotool ffmpeg tesseract; do
  command -v "$command" > /dev/null 2>&1 \
    || { printf 'FAIL required integration command missing: %s\n' "$command" >&2; exit 1; }
done
python3 -c 'from PIL import Image, ImageChops' > /dev/null 2>&1 \
  || { printf 'FAIL Python Pillow is required for the pixel comparison\n' >&2; exit 1; }
export PYTHONDONTWRITEBYTECODE=1
unset NPPLX_WINE_BIN

ARTIFACTS="${NPPLX_WINE_TEST_ARTIFACTS:-}"
if [ -n "$ARTIFACTS" ]; then
  mkdir -p -- "$ARTIFACTS"
  ARTIFACTS="$(cd "$ARTIFACTS" && pwd -P)"
  WORK="$ARTIFACTS"
  ROOT="$ARTIFACTS/root"
else
  WORK="$(mktemp -d /tmp/npplx-wine-ambience-test-XXXXXX)"
  ROOT="$WORK/root"
fi
case "$ROOT" in
  /tmp/npplx-wine-*) ;;
  *) printf 'FAIL refusing unsafe test root: %s\n' "$ROOT" >&2; exit 1 ;;
esac
RUNTIME_ROOT="${NPPLX_WINE_RUNTIME_ROOT:-$HOME/.local/share/npplx/wine-staging-11.23}"
export PATH="$RUNTIME_ROOT/opt/wine-staging/bin:$PATH"
export NPPLX_WINE_ROOT="$ROOT"
cleanup() {
  if [ -d "$ROOT/prefix" ]; then
    WINEPREFIX="$ROOT/prefix" wineboot -k > /dev/null 2>&1 || true
  fi
  if [ -z "$ARTIFACTS" ]; then rm -rf -- "$WORK"; fi
}
trap cleanup EXIT
rm -rf -- "$ROOT"

bash "$HERE/install-nppambience-wine.sh" > "$WORK/install.log" 2>&1
python3 "$HERE/npplx-notepadpp.py" version > "$WORK/version.log"
grep -q 'NppAmbience 1.0.0 by Konsales: installed' "$WORK/version.log"
grep -q 'wine-11.23 (Staging)' "$WORK/version.log"
printf '%s  %s\n' \
  '8357706ca654d091cd5a093abccfa2de640f9e20dbd28ac890f7002a56546e46' \
  "$ROOT/app/plugins/NppAmbience/NppAmbience.dll" | sha256sum -c - > "$WORK/dll-hash.log"

export NPPLX_WINE_TEST_WORK="$WORK"
export NPPLX_WINE_TEST_LAUNCHER="$HERE/npplx-notepadpp.py"
# The inner bash intentionally expands the exported variables at execution time.
# shellcheck disable=SC2016
timeout 150s xvfb-run -a -s '-screen 0 1280x800x24' bash -c '
  set -euo pipefail
  python3 "$NPPLX_WINE_TEST_LAUNCHER" launch > "$NPPLX_WINE_TEST_WORK/launch.log"
  window=""
  for _ in {1..30}; do
    window=$(xdotool search --onlyvisible --name "Notepad" 2>/dev/null | head -n 1 || true)
    [ -n "$window" ] && break
    sleep 1
  done
  [ -n "$window" ] || { echo "Notepad++ window did not appear" >&2; exit 1; }
  sleep 8
  xdotool getwindowname "$window" > "$NPPLX_WINE_TEST_WORK/window.txt"
  ffmpeg -loglevel error -f x11grab -video_size 1280x800 -i "$DISPLAY" \
    -frames:v 1 -y "$NPPLX_WINE_TEST_WORK/enabled.png"
  xdotool key alt+p
  sleep 2
  ffmpeg -loglevel error -f x11grab -video_size 1280x800 -i "$DISPLAY" \
    -frames:v 1 -y "$NPPLX_WINE_TEST_WORK/plugins.png"
  xdotool key Escape
  sleep 1
  xdotool key alt+p
  sleep 1
  xdotool key Down
  sleep 1
  xdotool key Right
  sleep 2
  ffmpeg -loglevel error -f x11grab -video_size 1280x800 -i "$DISPLAY" \
    -frames:v 1 -y "$NPPLX_WINE_TEST_WORK/ambience-menu.png"
  xdotool key Return
  sleep 2
  # Wine can retain the last composed frame until the editor repaints.
  xdotool key space
  sleep 3
  ffmpeg -loglevel error -f x11grab -video_size 1280x800 -i "$DISPLAY" \
    -frames:v 1 -y "$NPPLX_WINE_TEST_WORK/disabled.png"
  wineboot -k > /dev/null 2>&1 || true
'
tesseract "$WORK/plugins.png" "$WORK/plugins-ocr" > /dev/null 2>&1
tesseract "$WORK/ambience-menu.png" "$WORK/menu-ocr" > /dev/null 2>&1
grep -q 'NppAmbience' "$WORK/plugins-ocr.txt"
grep -q 'Light.*shadows' "$WORK/menu-ocr.txt"
grep -q 'Settings' "$WORK/menu-ocr.txt"
PLUGIN_LOG="$ROOT/app/plugins/Config/NppAmbience.log"
grep -q 'GpuDevice ready' "$PLUGIN_LOG"
grep -q 'Overlay attached' "$PLUGIN_LOG"
grep -q 'Effects disabled (menu)' "$PLUGIN_LOG"
grep -q 'Overlay detached' "$PLUGIN_LOG"
if grep -q 'DCompositionCreateDevice failed\|GPU setup failed' "$PLUGIN_LOG"; then
  printf 'FAIL DirectComposition/GPU setup failed\n' >&2
  exit 1
fi
python3 - "$WORK/enabled.png" "$WORK/disabled.png" > "$WORK/pixel-diff.txt" <<'PY'
import sys
from PIL import Image, ImageChops

enabled = Image.open(sys.argv[1]).convert("RGB")
disabled = Image.open(sys.argv[2]).convert("RGB")
difference = ImageChops.difference(enabled, disabled)
changed = sum(1 for pixel in difference.getdata() if max(pixel) > 10)
print(f"Changed pixels above threshold 10: {changed}")
print(f"Difference bounding box: {difference.getbbox()}")
if changed <= 5000:
    raise SystemExit("Overlay toggle did not change enough pixels")
PY
printf 'PASS: Konsales/NppAmbience renders and toggles its overlay under isolated Wine Staging.\n'
printf 'Evidence: %s\n' "$WORK"
