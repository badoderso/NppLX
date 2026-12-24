#!/usr/bin/env bash
# Install/remove a built package in a disposable DPKG root; never touches /usr.
set -euo pipefail
DEB="${1:-}"
[ -n "$DEB" ] || { printf 'Usage: %s /path/to/npplx.deb\n' "$0" >&2; exit 2; }
DEB="$(realpath "$DEB")"
[ -f "$DEB" ] || { printf 'Error: package not found: %s\n' "$DEB" >&2; exit 1; }
for command in dpkg dpkg-deb python3 sha256sum curl; do
  command -v "$command" >/dev/null 2>&1 || { printf 'Error: required command missing: %s\n' "$command" >&2; exit 1; }
done
WORK="$(mktemp -d /tmp/npplx-deb-test-XXXXXX)"
trap 'rm -rf -- "$WORK"' EXIT
ROOT="$WORK/root"
mkdir -p -- "$ROOT/var/lib/dpkg" "$ROOT/var/log" "$ROOT/home/testuser/.config/NppLX"
printf 'preserve-user-config\n' > "$ROOT/home/testuser/.config/NppLX/NppLX.conf"
CONFIG_HASH="$(sha256sum "$ROOT/home/testuser/.config/NppLX/NppLX.conf" | cut -d ' ' -f1)"
DPKG=(
  dpkg --force-not-root --force-script-chrootless --force-depends
  "--root=$ROOT" "--log=$ROOT/var/log/dpkg.log"
)
unset NPPLX_WINE_BIN NPPLX_WINE_RUNTIME_ROOT NPPLX_WINE_LAUNCHER NPPLX_AMBIENCE_INSTALLER

printf '==> Isolated install: %s\n' "$DEB"
"${DPKG[@]}" --install "$DEB"
for path in \
  usr/bin/npplx \
  usr/bin/npplx-notepadpp \
  usr/share/npplx/compat/install-notepadpp-wine.sh \
  usr/share/npplx/compat/install-nppambience-wine.sh \
  usr/share/npplx/compat/README.md \
  usr/share/applications/npplx.desktop \
  usr/share/icons/hicolor/scalable/apps/npplx.svg \
  usr/share/doc/npplx/copyright \
  usr/share/doc/npplx/changelog.Debian.gz \
  usr/share/man/man1/npplx.1.gz \
  usr/share/man/man1/npplx-notepadpp.1.gz; do
  [ -f "$ROOT/$path" ] || { printf 'FAIL missing payload: %s\n' "$path" >&2; exit 1; }
done
[ -x "$ROOT/usr/bin/npplx" ] && [ -x "$ROOT/usr/bin/npplx-notepadpp" ]
[ -x "$ROOT/usr/share/npplx/compat/install-nppambience-wine.sh" ]
PACK_COUNT="$(find "$ROOT/usr/share/npplx/i18n" -maxdepth 1 -type f -name '*.json' | wc -l)"
[ "$PACK_COUNT" -eq 82 ] || { printf 'FAIL language pack count: %s\n' "$PACK_COUNT" >&2; exit 1; }
EXPECTED_VER="$(grep -oE '[0-9]+\.[0-9]+\.[0-9]+' "$(dirname "$0")/../version.h" | head -n1)"
"$ROOT/usr/bin/npplx" --version | grep -q "^NppLX ${EXPECTED_VER//./\\.}$"
NPPLX_WINE_ROOT="$ROOT/wine" "$ROOT/usr/bin/npplx-notepadpp" version > "$WORK/launcher-version.log"
grep -q 'npplx-notepadpp 1.1.0' "$WORK/launcher-version.log"
grep -q 'Notepad++ portable: not installed' "$WORK/launcher-version.log"
# Execute the real installer in the installed bin/ + share/ layout with the
# original pinned ZIP. NPPLX_TEST_AMBIENCE_ZIP may reuse a local copy for an
# offline run. Only the installer's second curl is doubled; real sha256sum
# checks both pins and the installed DLL is compared byte-for-byte.
AMBIENCE_ROOT="$ROOT/wine"
RUNTIME_ROOT="$ROOT/wine-runtime"
MOCK_BIN="$WORK/mock-bin"
SYSTEM_BIN="$WORK/system-bin"
FIXTURE="$WORK/fixture"
mkdir -p -- \
  "$AMBIENCE_ROOT/app" "$AMBIENCE_ROOT/prefix" \
  "$RUNTIME_ROOT/opt/wine-staging/bin" "$MOCK_BIN" "$SYSTEM_BIN" "$FIXTURE"
printf '{"version":"8.9.9.1"}\n' > "$AMBIENCE_ROOT/app/version.json"
printf 'not-executed-in-this-test\n' > "$AMBIENCE_ROOT/app/notepad++.exe"
printf 'isolated-test-prefix\n' > "$AMBIENCE_ROOT/prefix/system.reg"
cat > "$RUNTIME_ROOT/opt/wine-staging/bin/wine" <<'EOF'
#!/bin/sh
set -eu
[ "${1:-}" = "--version" ] || exit 0
printf '%s\n' 'wine-11.23 (Staging)'
EOF
chmod 755 "$RUNTIME_ROOT/opt/wine-staging/bin/wine"
FIXTURE_ZIP="${NPPLX_TEST_AMBIENCE_ZIP:-}"
if [ -z "$FIXTURE_ZIP" ]; then
  FIXTURE_ZIP="$FIXTURE/nppambience.zip"
  curl --fail --location --silent --show-error --retry 3 --proto '=https' --tlsv1.2 \
    'https://github.com/Konsales/NppAmbience/releases/download/v1.0.0/NppAmbience-1.0.0-x64.zip' \
    --output "$FIXTURE_ZIP"
fi
FIXTURE_ZIP="$(realpath "$FIXTURE_ZIP")"
printf '%s  %s\n' \
  '724b1dd99c175dc6059391a9c414c3b53f897bde9d5a5f04b1d3cfb6c421983f' \
  "$FIXTURE_ZIP" | sha256sum -c -
python3 - "$FIXTURE_ZIP" "$FIXTURE/NppAmbience.dll" <<'PY'
from pathlib import Path
import sys
import zipfile

with zipfile.ZipFile(sys.argv[1]) as archive:
    Path(sys.argv[2]).write_bytes(archive.read("NppAmbience.dll"))
PY
printf '%s  %s\n' \
  '8357706ca654d091cd5a093abccfa2de640f9e20dbd28ac890f7002a56546e46' \
  "$FIXTURE/NppAmbience.dll" | sha256sum -c -
cat > "$MOCK_BIN/curl" <<'EOF'
#!/bin/sh
set -eu
output=""
while [ "$#" -gt 0 ]; do
  if [ "$1" = "--output" ]; then
    output="$2"
    shift 2
  else
    shift
  fi
done
[ -n "$output" ]
cp "$NPPLX_TEST_AMBIENCE_ZIP" "$output"
EOF
chmod 755 "$MOCK_BIN/curl"
for command in bash python3 dpkg-deb unzip sha256sum dirname mkdir rm mktemp mv install basename cp cat; do
  ln -s "$(command -v "$command")" "$SYSTEM_BIN/$command"
done
if PATH="$MOCK_BIN:$SYSTEM_BIN" command -v npplx-notepadpp > /dev/null 2>&1; then
  printf 'FAIL test PATH unexpectedly contains another npplx-notepadpp\n' >&2
  exit 1
fi
PATH="$MOCK_BIN:$SYSTEM_BIN" \
NPPLX_TEST_AMBIENCE_ZIP="$FIXTURE_ZIP" \
NPPLX_WINE_ROOT="$AMBIENCE_ROOT" \
NPPLX_WINE_RUNTIME_ROOT="$RUNTIME_ROOT" \
  "$ROOT/usr/bin/npplx-notepadpp" setup-ambience > "$WORK/ambience-setup-command.log"
PID="$(sed -n 's/.*PID \([0-9][0-9]*\).*/\1/p' "$WORK/ambience-setup-command.log")"
[ -n "$PID" ]
AMBIENCE_LOG="$AMBIENCE_ROOT/ambience-setup.log"
READY=0
for _ in {1..200}; do
  if [ -f "$AMBIENCE_LOG" ] && \
      grep -q 'The plugin runs only after an explicit Notepad++ start' "$AMBIENCE_LOG"; then
    READY=1
    break
  fi
  if ! kill -0 "$PID" 2>/dev/null; then
    break
  fi
  sleep 0.1
done
[ "$READY" -eq 1 ] || { cat "$AMBIENCE_LOG" >&2; exit 1; }
grep -q 'NppAmbience 1.0.0 by Konsales is installed' "$AMBIENCE_LOG"
grep -F -q "Installed: $AMBIENCE_ROOT/app/plugins/NppAmbience/NppAmbience.dll" "$AMBIENCE_LOG"
cmp "$FIXTURE/NppAmbience.dll" \
  "$AMBIENCE_ROOT/app/plugins/NppAmbience/NppAmbience.dll"
printf '==> Real installed-layout installer log\n'
cat "$AMBIENCE_LOG"
[ "$(sha256sum "$ROOT/home/testuser/.config/NppLX/NppLX.conf" | cut -d ' ' -f1)" = "$CONFIG_HASH" ]

printf '==> Isolated remove\n'
"${DPKG[@]}" --remove npplx
for path in \
  usr/bin/npplx \
  usr/bin/npplx-notepadpp \
  usr/share/npplx/compat/install-notepadpp-wine.sh \
  usr/share/npplx/compat/install-nppambience-wine.sh \
  usr/share/npplx/compat/README.md \
  usr/share/npplx/i18n/LANGPACKS.md \
  usr/share/applications/npplx.desktop \
  usr/share/icons/hicolor/scalable/apps/npplx.svg \
  usr/share/doc/npplx/README.md \
  usr/share/doc/npplx/README.compat.md \
  usr/share/doc/npplx/copyright \
  usr/share/doc/npplx/changelog.Debian.gz \
  usr/share/lintian/overrides/npplx \
  usr/share/man/man1/npplx.1.gz \
  usr/share/man/man1/npplx-notepadpp.1.gz; do
  [ ! -e "$ROOT/$path" ] || { printf 'FAIL payload remained after remove: %s\n' "$path" >&2; exit 1; }
done
if [ -d "$ROOT/usr/share/npplx/i18n" ] && \
    find "$ROOT/usr/share/npplx/i18n" -maxdepth 1 -type f -name '*.json' | grep -q .; then
  printf 'FAIL language packs remained after remove\n' >&2
  exit 1
fi
[ "$(sha256sum "$ROOT/home/testuser/.config/NppLX/NppLX.conf" | cut -d ' ' -f1)" = "$CONFIG_HASH" ]
printf 'PASS: isolated DEB install/remove, real installed-layout ambience installer, 82 packs and config preservation.\n'
