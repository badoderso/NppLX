#!/usr/bin/env bash
# Install/remove a built package in a disposable DPKG root; never touches /usr.
set -euo pipefail
DEB="${1:-}"
[ -n "$DEB" ] || { printf 'Usage: %s /path/to/npplx.deb\n' "$0" >&2; exit 2; }
DEB="$(realpath "$DEB")"
[ -f "$DEB" ] || { printf 'Error: package not found: %s\n' "$DEB" >&2; exit 1; }
for command in dpkg dpkg-deb python3 sha256sum; do
  command -v "$command" >/dev/null 2>&1 || { printf 'Error: required command missing: %s\n' "$command" >&2; exit 1; }
done
WORK="$(mktemp -d /tmp/npplx-deb-test-XXXXXX)"
trap 'rm -rf -- "$WORK"' EXIT
ROOT="$WORK/root"
mkdir -p -- "$ROOT/var/lib/dpkg" "$ROOT/var/log" "$ROOT/home/jonas/.config/NppLX"
printf 'preserve-user-config\n' > "$ROOT/home/jonas/.config/NppLX/NppLX.conf"
CONFIG_HASH="$(sha256sum "$ROOT/home/jonas/.config/NppLX/NppLX.conf" | cut -d ' ' -f1)"
DPKG=(
  dpkg --force-not-root --force-script-chrootless --force-depends
  "--root=$ROOT" "--log=$ROOT/var/log/dpkg.log"
)
unset NPPLX_WINE_BIN NPPLX_WINE_RUNTIME_ROOT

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
"$ROOT/usr/bin/npplx" --version | grep -q '^NppLX 1\.5\.0$'
NPPLX_WINE_ROOT="$ROOT/wine" "$ROOT/usr/bin/npplx-notepadpp" version > "$WORK/launcher-version.log"
grep -q 'npplx-notepadpp 1.1.0' "$WORK/launcher-version.log"
grep -q 'Notepad++ portable: not installed' "$WORK/launcher-version.log"
[ "$(sha256sum "$ROOT/home/jonas/.config/NppLX/NppLX.conf" | cut -d ' ' -f1)" = "$CONFIG_HASH" ]

printf '==> Isolated remove\n'
"${DPKG[@]}" --remove npplx
for path in \
  usr/bin/npplx \
  usr/bin/npplx-notepadpp \
  usr/share/npplx/compat/install-notepadpp-wine.sh \
  usr/share/npplx/compat/install-nppambience-wine.sh \
  usr/share/applications/npplx.desktop \
  usr/share/icons/hicolor/scalable/apps/npplx.svg \
  usr/share/man/man1/npplx.1.gz \
  usr/share/man/man1/npplx-notepadpp.1.gz; do
  [ ! -e "$ROOT/$path" ] || { printf 'FAIL payload remained after remove: %s\n' "$path" >&2; exit 1; }
done
[ "$(sha256sum "$ROOT/home/jonas/.config/NppLX/NppLX.conf" | cut -d ' ' -f1)" = "$CONFIG_HASH" ]
printf 'PASS: isolated DEB install/remove, 82 packs, launcher and config preservation.\n'
