#!/usr/bin/env bash
# Install the official Notepad++ portable x64 ZIP into an isolated user prefix.
# No sudo, no system Wine prefix and no implicit plugin download are used.
set -euo pipefail

NPP_VERSION="8.9.9.1"
# Cross-checked 2026-12-22 against the official release asset:
# https://github.com/notepad-plus-plus/notepad-plus-plus/releases/download/v8.9.9.1/npp.8.9.9.1.checksums.sha256
NPP_SHA256="cbcefa34677e10fe6dd19802f7d6b3b9860cd6de62afeaae7680e09c51b47779"
NPP_URL="https://github.com/notepad-plus-plus/notepad-plus-plus/releases/download/v${NPP_VERSION}/npp.${NPP_VERSION}.portable.x64.zip"
ROOT="${NPPLX_WINE_ROOT:-$HOME/.local/share/npplx/notepadpp-wine}"

note() { printf '==> %s\n' "$*"; }
die() { printf 'Error: %s\n' "$*" >&2; exit 1; }

for command in wine python3 curl unzip sha256sum; do
  command -v "$command" > /dev/null 2>&1 || die "Required command missing: $command"
done
[[ "$ROOT" = /* ]] || die "NPPLX_WINE_ROOT must be absolute"
[[ "$ROOT" != *$'\n'* && "$ROOT" != *$'\r'* ]] || die "Unsafe wine root"
[[ ! "$ROOT" =~ (^|/)\.\.?(/|$) ]] || die "Wine root must not contain . or .. components"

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

assert_no_symlinks "$ROOT"
mkdir -p -- "$ROOT"
assert_no_symlinks "$ROOT"
ROOT="$(cd "$ROOT" && pwd -P)"
APP="$ROOT/app"
PREFIX="$ROOT/prefix"

have_app=0
if [ -f "$APP/version.json" ] && [ -f "$APP/notepad++.exe" ]; then
  installed_version="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["version"])' "$APP/version.json")"
  if [ "$installed_version" = "$NPP_VERSION" ]; then
    have_app=1
  else
    die "Existing app version $installed_version differs from $NPP_VERSION; refusing to overwrite $APP"
  fi
elif [ -e "$APP" ]; then
  die "Existing unrecognised app directory; move it aside manually: $APP"
fi
if [ "$have_app" -eq 1 ] && [ -f "$PREFIX/system.reg" ]; then
  note "Notepad++ $NPP_VERSION and the isolated Wine prefix are already installed."
  exit 0
fi

if [ "$have_app" -eq 0 ]; then
WORK="$(mktemp -d "${TMPDIR:-/tmp}/npplx-wine-download-XXXXXX")"
NEW_APP="$ROOT/.app.new.$$"
cleanup() {
  rm -rf -- "$WORK"
  if [ -d "$NEW_APP" ]; then rm -rf -- "$NEW_APP"; fi
}
trap cleanup EXIT

note "Downloading official Notepad++ $NPP_VERSION portable x64 ..."
curl --fail --location --silent --show-error --proto '=https' --tlsv1.2 \
  "$NPP_URL" --output "$WORK/npp.zip"
printf '%s  %s\n' "$NPP_SHA256" "$WORK/npp.zip" | sha256sum -c -

python3 - "$WORK/npp.zip" <<'PY'
import stat
import sys
import zipfile
with zipfile.ZipFile(sys.argv[1]) as archive:
    for info in archive.infolist():
        name = info.filename
        parts = name.replace("\\", "/").split("/")
        mode = info.external_attr >> 16
        if name.startswith(("/", "\\")) or ".." in parts or "\\" in name:
            raise SystemExit(f"Unsafe ZIP member: {name!r}")
        if stat.S_ISLNK(mode):
            raise SystemExit(f"ZIP symlink refused: {name!r}")
PY

mkdir -p -- "$NEW_APP"
assert_no_symlinks "$NEW_APP"
unzip -q "$WORK/npp.zip" -d "$NEW_APP"
[ -f "$NEW_APP/notepad++.exe" ] \
  || die "Unexpected portable layout: notepad++.exe is not at the archive root"
EXE_SHA256="$(sha256sum "$NEW_APP/notepad++.exe" | cut -d ' ' -f1)"
python3 - "$NEW_APP/version.json" "$NPP_VERSION" "$NPP_SHA256" "$EXE_SHA256" "$NPP_URL" <<'PY'
import json
import sys
path, version, archive_hash, exe_hash, url = sys.argv[1:]
with open(path, "w", encoding="utf-8") as handle:
    json.dump({
        "version": version,
        "archive_sha256": archive_hash,
        "executable_sha256": exe_hash,
        "source": url,
    }, handle, indent=2, sort_keys=True)
    handle.write("\n")
PY
mv -- "$NEW_APP" "$APP"
trap - EXIT
rm -rf -- "$WORK"
fi

note "Initialising isolated Wine prefix (no system prefix) ..."
mkdir -p -- "$PREFIX"
assert_no_symlinks "$PREFIX"
if [ -n "${DISPLAY:-}" ]; then
  timeout 180s env WINEPREFIX="$PREFIX" WINEARCH=win64 \
    WINEDLLOVERRIDES='winemenubuilder.exe=d' WINEDEBUG='-all' \
    wineboot --init
elif command -v xvfb-run > /dev/null 2>&1; then
  timeout 180s xvfb-run -a env WINEPREFIX="$PREFIX" WINEARCH=win64 \
    WINEDLLOVERRIDES='winemenubuilder.exe=d' WINEDEBUG='-all' \
    wineboot --init
else
  die "DISPLAY is unset and xvfb-run is unavailable for Wine initialisation"
fi
for _ in {1..60}; do
  [ -f "$PREFIX/system.reg" ] && break
  sleep 1
done
[ -f "$PREFIX/system.reg" ] || die "Wine prefix initialization did not create system.reg"
note "Installed Notepad++ $NPP_VERSION under $APP"
note "Wine prefix: $PREFIX"
note "Start with: npplx-notepadpp launch"
