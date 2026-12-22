#!/usr/bin/env bash
# Build a simple rootless Debian package for Ubuntu 26.04 amd64.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
OUT_DIR="${1:-$ROOT/dist}"
VERSION="$(sed -n 's/^#define NPPLX_VERSION "\(.*\)"/\1/p' "$ROOT/version.h")"
DEB_VERSION="${VERSION}-1"
ARCH="amd64"
BASE="npplx_${DEB_VERSION}_${ARCH}.deb"
[ -n "$VERSION" ] || { printf 'Error: version.h has no NPPLX_VERSION\n' >&2; exit 1; }
for command in cmake g++ dpkg-deb dpkg-shlibdeps python3 sha256sum strip; do
  command -v "$command" >/dev/null 2>&1 || { printf 'Error: required command missing: %s\n' "$command" >&2; exit 1; }
done
WORK="$(mktemp -d /tmp/npplx-deb-build-XXXXXX)"
trap 'rm -rf -- "$WORK"' EXIT
BUILD="$WORK/build"
PKG="$WORK/debian/npplx"
mkdir -p -- "$PKG" "$OUT_DIR" "$WORK/debian"
cp "$ROOT/packaging/debian/control" "$WORK/debian/control"
OUT_DIR="$(cd "$OUT_DIR" && pwd -P)"

printf '==> Building NppLX %s for %s\n' "$DEB_VERSION" "$ARCH"
cmake -S "$ROOT" -B "$BUILD" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_EXTENSIONS=OFF \
  -DCMAKE_CXX_FLAGS='-Wall -Wextra -Wpedantic -Werror'
cmake --build "$BUILD" --parallel "$(nproc 2>/dev/null || printf '2')"
[ "$("$BUILD/npplx" --version)" = "NppLX $VERSION" ] \
  || { printf 'Error: binary version mismatch\n' >&2; exit 1; }

install -D -m 755 "$BUILD/npplx" "$PKG/usr/bin/npplx"
strip --strip-unneeded "$PKG/usr/bin/npplx"
install -D -m 755 "$ROOT/compat/npplx-notepadpp.py" "$PKG/usr/bin/npplx-notepadpp"
install -D -m 755 "$ROOT/compat/install-notepadpp-wine.sh" \
  "$PKG/usr/share/npplx/compat/install-notepadpp-wine.sh"
install -D -m 755 "$ROOT/compat/install-nppambience-wine.sh" \
  "$PKG/usr/share/npplx/compat/install-nppambience-wine.sh"
install -D -m 644 "$ROOT/compat/README.md" "$PKG/usr/share/npplx/compat/README.md"
install -D -m 644 "$ROOT/assets/npplx.desktop" "$PKG/usr/share/applications/npplx.desktop"
install -D -m 644 "$ROOT/assets/npplx.svg" "$PKG/usr/share/icons/hicolor/scalable/apps/npplx.svg"
mkdir -p -- "$PKG/usr/share/npplx/i18n" "$PKG/usr/share/doc/npplx"
find "$ROOT/i18n" -maxdepth 1 -type f -name '*.json' \
  -exec install -m 644 -t "$PKG/usr/share/npplx/i18n" {} +
install -m 644 "$ROOT/i18n/LANGPACKS.md" "$PKG/usr/share/npplx/i18n/LANGPACKS.md"
install -m 644 "$ROOT/README.md" "$PKG/usr/share/doc/npplx/README.md"
install -m 644 "$ROOT/compat/README.md" "$PKG/usr/share/doc/npplx/README.compat.md"
install -m 644 "$ROOT/packaging/debian/copyright-header" \
  "$PKG/usr/share/doc/npplx/copyright"
gzip -9n -c "$ROOT/packaging/debian/changelog" \
  > "$PKG/usr/share/doc/npplx/changelog.Debian.gz"
install -D -m 644 "$ROOT/packaging/debian/npplx.1" \
  "$PKG/usr/share/man/man1/npplx.1"
install -D -m 644 "$ROOT/packaging/debian/npplx-notepadpp.1" \
  "$PKG/usr/share/man/man1/npplx-notepadpp.1"
gzip -9n -f "$PKG/usr/share/man/man1/npplx.1" "$PKG/usr/share/man/man1/npplx-notepadpp.1"
install -D -m 644 "$ROOT/packaging/debian/lintian-overrides" \
  "$PKG/usr/share/lintian/overrides/npplx"

INSTALLED_SIZE="$(du -sk --apparent-size "$PKG" | awk '{print $1}')"
printf '==> Deriving shared-library dependencies with dpkg-shlibdeps\n'
SHLIBS_OUTPUT="$(cd "$WORK" && \
  dpkg-shlibdeps --package=npplx -S"$PKG" -O -e"$PKG/usr/bin/npplx")"
printf '%s\n' "$SHLIBS_OUTPUT"
SHLIBS="$(sed -n 's/^shlibs:Depends=//p' <<<"$SHLIBS_OUTPUT")"
[ -n "$SHLIBS" ] || { printf 'Error: dpkg-shlibdeps returned no dependencies\n' >&2; exit 1; }

mkdir -p -- "$PKG/DEBIAN"
cat > "$PKG/DEBIAN/control" <<EOF
Package: npplx
Version: $DEB_VERSION
Section: editors
Priority: optional
Architecture: $ARCH
Maintainer: badoderso <badoderso@users.noreply.github.com>
Installed-Size: $INSTALLED_SIZE
Depends: $SHLIBS, python3
Suggests: wine, curl, unzip
Homepage: https://github.com/badoderso/NppLX
Description: tabbed text editor in the style of Notepad++
 NppLX is a C++17/Qt6 editor with QScintilla, tabs, search/replace,
 Markdown preview, PDF export and optional code execution.
 Original Windows plugins can run in a separate portable Notepad++
 process under Wine. Dedicated setup supports NppAmbience by Konsales
 with a user-local Wine Staging runtime; Wine is not a sandbox.
EOF
install -m 755 "$ROOT/packaging/debian/postinst" "$PKG/DEBIAN/postinst"
install -m 755 "$ROOT/packaging/debian/postrm" "$PKG/DEBIAN/postrm"
find "$PKG" -type d -exec chmod 755 {} +
find "$PKG" -type f -exec chmod 644 {} +
chmod 755 \
  "$PKG/usr/bin/npplx" \
  "$PKG/usr/bin/npplx-notepadpp" \
  "$PKG/usr/share/npplx/compat/install-notepadpp-wine.sh" \
  "$PKG/usr/share/npplx/compat/install-nppambience-wine.sh" \
  "$PKG/DEBIAN/postinst" "$PKG/DEBIAN/postrm"

printf '==> Building %s\n' "$OUT_DIR/$BASE"
dpkg-deb --build --root-owner-group "$PKG" "$OUT_DIR/$BASE"
dpkg-deb --info "$OUT_DIR/$BASE"
dpkg-deb --contents "$OUT_DIR/$BASE"
(cd "$OUT_DIR" && sha256sum "$BASE" > "$BASE.sha256")
printf 'DEB=%s\nSHA256=%s\n' "$OUT_DIR/$BASE" "$OUT_DIR/$BASE.sha256"
