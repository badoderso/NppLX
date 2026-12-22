#!/usr/bin/env bash
# Install Konsales/NppAmbience and its tested Wine Staging runtime in user space.
# No sudo, no system Wine changes and no implicit execution of the plugin.
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"

AMBIENCE_VERSION="1.0.0"
AMBIENCE_URL="https://github.com/Konsales/NppAmbience/releases/download/v${AMBIENCE_VERSION}/NppAmbience-${AMBIENCE_VERSION}-x64.zip"
AMBIENCE_ZIP_SHA256="724b1dd99c175dc6059391a9c414c3b53f897bde9d5a5f04b1d3cfb6c421983f"
AMBIENCE_DLL_SHA256="8357706ca654d091cd5a093abccfa2de640f9e20dbd28ac890f7002a56546e46"
WINE_VERSION="11.23"
WINE_URL="https://dl.winehq.org/wine-builds/ubuntu/pool/main/w/wine-staging/wine-staging_${WINE_VERSION}~resolute-1_amd64.deb"
WINE_DEB_SHA256="91ce6c9d4f6b0164e411f7769e3d1413915866755a620f9baf91b41aba8960ca"
ROOT="${NPPLX_WINE_ROOT:-$HOME/.local/share/npplx/notepadpp-wine}"
RUNTIME_ROOT="${NPPLX_WINE_RUNTIME_ROOT:-$HOME/.local/share/npplx/wine-staging-${WINE_VERSION}}"

note() { printf '==> %s\n' "$*"; }
die() { printf 'Error: %s\n' "$*" >&2; exit 1; }

for command in python3 curl sha256sum dpkg-deb; do
  command -v "$command" > /dev/null 2>&1 || die "Required command missing: $command"
done
LAUNCHER="${NPPLX_WINE_LAUNCHER:-}"
if [ -z "$LAUNCHER" ] && [ -f "$HERE/npplx-notepadpp.py" ]; then
  LAUNCHER="$HERE/npplx-notepadpp.py"
fi
if [ -z "$LAUNCHER" ]; then
  LAUNCHER="$(command -v npplx-notepadpp || true)"
fi
[[ "$LAUNCHER" = /* && -f "$LAUNCHER" ]] \
  || die "npplx-notepadpp launcher not found; reinstall NppLX or set NPPLX_WINE_LAUNCHER"
for path in "$ROOT" "$RUNTIME_ROOT"; do
  [[ "$path" = /* ]] || die "Wine paths must be absolute: $path"
  [[ "$path" != "/" ]] || die "Refusing unsafe Wine root: $path"
  [[ "$path" != *$'\n'* && "$path" != *$'\r'* ]] || die "Unsafe Wine path"
  [[ ! "$path" =~ (^|/)\.\.?(/|$) ]] || die "Wine path must not contain . or .. components"
done

assert_no_symlinks() {
  local path="$1" current="/" component
  local -a components=()
  IFS='/' read -r -a components <<< "$path"
  for component in "${components[@]}"; do
    [ -n "$component" ] || continue
    current="${current%/}/$component"
    [ ! -L "$current" ] || die "Symlink in Wine path: $current"
  done
}
assert_no_symlinks "$LAUNCHER"
assert_no_symlinks "$ROOT"
assert_no_symlinks "$RUNTIME_ROOT"
mkdir -p -- "$ROOT" "$(dirname "$RUNTIME_ROOT")"
assert_no_symlinks "$ROOT"
assert_no_symlinks "$RUNTIME_ROOT"
ROOT="$(cd "$ROOT" && pwd -P)"
RUNTIME_PARENT="$(dirname "$RUNTIME_ROOT")"
RUNTIME_PARENT="$(cd "$RUNTIME_PARENT" && pwd -P)"
RUNTIME_ROOT="$RUNTIME_PARENT/$(basename "$RUNTIME_ROOT")"
RUNTIME_DIR="$RUNTIME_ROOT/opt/wine-staging"
WINE_BIN="$RUNTIME_DIR/bin/wine"

WORK="$(mktemp -d "${TMPDIR:-/tmp}/npplx-ambience-setup-XXXXXX")"
NEW_RUNTIME=""
cleanup() {
  rm -rf -- "$WORK"
  if [ -n "$NEW_RUNTIME" ] && [ -d "$NEW_RUNTIME" ]; then
    rm -rf -- "$NEW_RUNTIME"
  fi
}
trap cleanup EXIT

runtime_valid=0
if [ -x "$WINE_BIN" ]; then
  runtime_version="$("$WINE_BIN" --version 2>/dev/null || true)"
  if [ "$runtime_version" = "wine-${WINE_VERSION} (Staging)" ]; then
    runtime_valid=1
    note "Compatible $runtime_version is already installed."
  fi
fi
if [ "$runtime_valid" -eq 0 ]; then
  [ ! -e "$RUNTIME_ROOT" ] \
    || die "Existing unrecognised runtime directory; move it aside manually: $RUNTIME_ROOT"
  note "Downloading isolated Wine Staging $WINE_VERSION for DirectComposition ..."
  curl --fail --location --silent --show-error --retry 3 --proto '=https' --tlsv1.2 \
    "$WINE_URL" --output "$WORK/wine-staging.deb"
  printf '%s  %s\n' "$WINE_DEB_SHA256" "$WORK/wine-staging.deb" | sha256sum -c -
  NEW_RUNTIME="${RUNTIME_ROOT}.new.$$"
  [ ! -e "$NEW_RUNTIME" ] || die "Temporary runtime already exists: $NEW_RUNTIME"
  mkdir -p -- "$NEW_RUNTIME"
  dpkg-deb -x "$WORK/wine-staging.deb" "$NEW_RUNTIME"
  runtime_version="$("$NEW_RUNTIME/opt/wine-staging/bin/wine" --version 2>/dev/null || true)"
  [ "$runtime_version" = "wine-${WINE_VERSION} (Staging)" ] \
    || die "Unexpected Wine runtime: $runtime_version"
  mv -- "$NEW_RUNTIME" "$RUNTIME_ROOT"
  NEW_RUNTIME=""
fi
export PATH="$RUNTIME_DIR/bin:$PATH"

note "Installing the pinned portable Notepad++ with the compatible Wine runtime ..."
NPPLX_WINE_ROOT="$ROOT" bash "$HERE/install-notepadpp-wine.sh"

note "Downloading Konsales/NppAmbience $AMBIENCE_VERSION x64 ..."
curl --fail --location --silent --show-error --retry 3 --proto '=https' --tlsv1.2 \
  "$AMBIENCE_URL" --output "$WORK/nppambience.zip"
printf '%s  %s\n' "$AMBIENCE_ZIP_SHA256" "$WORK/nppambience.zip" | sha256sum -c -
python3 - "$WORK/nppambience.zip" "$WORK/plugin" <<'PY'
import stat
import sys
from pathlib import Path
import zipfile

archive_path, output = sys.argv[1:]
output = Path(output)
output.mkdir()
expected = {"NppAmbience.dll", "LICENSE.txt", "README.txt"}
with zipfile.ZipFile(archive_path) as archive:
    names = set(archive.namelist())
    if names != expected:
        raise SystemExit(f"Unexpected NppAmbience archive members: {sorted(names)!r}")
    for info in archive.infolist():
        name = info.filename
        parts = name.replace("\\", "/").split("/")
        mode = info.external_attr >> 16
        if (name.startswith(("/", "\\")) or ".." in parts or "\\" in name
                or len(parts) != 1 or stat.S_ISLNK(mode)):
            raise SystemExit(f"Unsafe ZIP member: {name!r}")
        (output / name).write_bytes(archive.read(info))
PY
printf '%s  %s\n' "$AMBIENCE_DLL_SHA256" "$WORK/plugin/NppAmbience.dll" | sha256sum -c -
NPPLX_WINE_ROOT="$ROOT" python3 "$LAUNCHER" install-plugin \
  "$WORK/plugin/NppAmbience.dll"
PLUGIN_DIR="$ROOT/app/plugins/NppAmbience"
assert_no_symlinks "$PLUGIN_DIR"
for name in LICENSE.txt README.txt; do
  [ ! -L "$PLUGIN_DIR/$name" ] || die "Symlink destination: $PLUGIN_DIR/$name"
  install -m 644 "$WORK/plugin/$name" "$PLUGIN_DIR/$name"
done
python3 - "$PLUGIN_DIR/compat-version.json" "$AMBIENCE_VERSION" \
  "$AMBIENCE_ZIP_SHA256" "$AMBIENCE_DLL_SHA256" "$AMBIENCE_URL" \
  "$WINE_VERSION" "$WINE_DEB_SHA256" "$WINE_URL" <<'PY'
import json
import os
import sys
import tempfile

path, ambience, zip_hash, dll_hash, url, wine, wine_hash, wine_url = sys.argv[1:]
data = {
    "plugin": "NppAmbience",
    "author": "Konsales",
    "license": "GPL-3.0-or-later",
    "version": ambience,
    "archive_sha256": zip_hash,
    "dll_sha256": dll_hash,
    "source": url,
    "wine_staging_version": wine,
    "wine_deb_sha256": wine_hash,
    "wine_source": wine_url,
}
with tempfile.NamedTemporaryFile("w", encoding="utf-8", dir=os.path.dirname(path),
                                 delete=False) as handle:
    temporary = handle.name
    json.dump(data, handle, indent=2, sort_keys=True)
    handle.write("\n")
    handle.flush()
    os.fsync(handle.fileno())
os.replace(temporary, path)
PY
note "NppAmbience $AMBIENCE_VERSION by Konsales is installed."
note "Start with: npplx-notepadpp launch"
note "The plugin runs only after an explicit Notepad++ start; Wine is not a sandbox."
