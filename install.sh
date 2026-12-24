#!/usr/bin/env bash
# NppLX installer: checks and installs dependencies, builds and installs NppLX.
#
# Usage:
#   ./install.sh                          install to /usr/local (default)
#   PREFIX="$HOME/.local" ./install.sh    install into the user directory (no root)
#   ./install.sh --migrate-legacy         adopt verified pre-manifest NppLX files
#   ./install.sh --uninstall              remove only manifest-owned, unmodified files
#
# Installations are recorded with SHA-256 hashes in PREFIX/share/npplx.
# Foreign files, symlinks and files modified after installation are never
# overwritten or removed. --migrate-legacy is intended only after manually
# verifying that an old pre-manifest installation really belongs to NppLX.
set -euo pipefail

PREFIX="${PREFIX:-/usr/local}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
MANIFEST_REL="share/npplx/install-manifest.sha256"
MIGRATE_LEGACY=0
MANIFEST_LOADED=0

declare -a SOURCE_FILES=()
declare -a REL_PATHS=()
declare -a FILE_MODES=()
declare -A OLD_HASHES=()
declare -A NEW_HASHES=()

note() { printf '==> %s\n' "$*"; }
die()  { printf 'Error: %s\n' "$*" >&2; exit 1; }

have_root()  { [ "$(id -u)" -eq 0 ]; }

run_root() {
  if have_root; then "$@";
  elif command -v sudo > /dev/null 2>&1; then sudo "$@";
  else die "Root privileges required, but sudo is not available."; fi
}

normalize_prefix() {
  [[ "$PREFIX" = /* ]] || die "PREFIX must be an absolute path: $PREFIX"
  [[ "$PREFIX" != *$'\n'* && "$PREFIX" != *$'\r'* ]] || die "Unsafe PREFIX"
  PREFIX="$(realpath -m -- "$PREFIX")"
  [ "$PREFIX" != "/" ] || die "Refusing to use / as PREFIX"
}

valid_relative_path() {
  local rel="$1" base
  [[ "$rel" != /* && "$rel" != *//* ]] || return 1
  [[ ! "$rel" =~ (^|/)\.\.?(/|$) ]] || return 1
  case "$rel" in
    bin/npplx|bin/npplx-notepadpp|share/applications/npplx.desktop|share/icons/hicolor/scalable/apps/npplx.svg|share/npplx/i18n/LANGPACKS.md|share/npplx/compat/install-notepadpp-wine.sh|share/npplx/compat/install-nppambience-wine.sh|share/npplx/compat/README.md)
      return 0
      ;;
    share/npplx/i18n/*.json)
      [ "${rel%/*}" = "share/npplx/i18n" ] || return 1
      base="${rel##*/}"
      [[ "$base" =~ ^[a-z]{2,3}(-[a-z0-9]{1,8})*\.json$ ]]
      ;;
    *)
      return 1
      ;;
  esac
}

assert_safe_destination() {
  local rel="$1" parent current component
  local -a components=()
  parent="${rel%/*}"
  [ "$parent" != "$rel" ] || die "Unsafe destination without parent: $rel"
  current="$PREFIX"
  IFS='/' read -r -a components <<< "$parent"
  for component in "${components[@]}"; do
    [ -n "$component" ] || continue
    current="$current/$component"
    [ ! -L "$current" ] || die "Refusing symlink in installation path: $current"
    if [ -e "$current" ] && [ ! -d "$current" ]; then
      die "Refusing non-directory in installation path: $current"
    fi
  done
  [ ! -L "$PREFIX/$rel" ] || die "Refusing symlink destination: $PREFIX/$rel"
}

hash_file() {
  sha256sum -- "$1" | cut -d ' ' -f1
}

load_manifest() {
  local manifest="$PREFIX/$MANIFEST_REL" line hash rel
  OLD_HASHES=()
  MANIFEST_LOADED=0
  assert_safe_destination "$MANIFEST_REL"
  if [ ! -e "$manifest" ]; then
    return 0
  fi
  [ -f "$manifest" ] || die "Manifest is not a regular file: $manifest"
  MANIFEST_LOADED=1
  while IFS= read -r line || [ -n "$line" ]; do
    [ -n "$line" ] || continue
    if [[ "$line" =~ ^([0-9a-f]{64})\ \ (.+)$ ]]; then
      hash="${BASH_REMATCH[1]}"
      rel="${BASH_REMATCH[2]}"
    else
      die "Malformed manifest line in $manifest"
    fi
    valid_relative_path "$rel" || die "Unsafe path in manifest: $rel"
    [ -z "${OLD_HASHES[$rel]+present}" ] || die "Duplicate manifest path: $rel"
    OLD_HASHES["$rel"]="$hash"
  done < "$manifest"
  for rel in "${!OLD_HASHES[@]}"; do
    assert_safe_destination "$rel"
  done
}

pm_detect() {
  if command -v apt-get > /dev/null 2>&1; then echo apt;
  elif command -v pacman  > /dev/null 2>&1; then echo pacman;
  elif command -v dnf     > /dev/null 2>&1; then echo dnf;
  elif command -v zypper  > /dev/null 2>&1; then echo zypper;
  else echo none; fi
}

deps_missing() {
  command -v g++        > /dev/null 2>&1 || return 0
  command -v cmake      > /dev/null 2>&1 || return 0
  command -v pkg-config > /dev/null 2>&1 || return 0
  command -v python3     > /dev/null 2>&1 || return 0
  pkg-config --exists Qt6Widgets 2> /dev/null || return 0
  if ! pkg-config --exists Qt6Qscintilla 2> /dev/null \
     && ! pkg-config --exists qscintilla2_qt6 2> /dev/null \
     && ! (ldconfig -p 2> /dev/null | grep -i qscintilla > /dev/null); then
    return 0
  fi
  return 1
}

deps_install() {
  local pm; pm="$(pm_detect)"
  case "$pm" in
    apt)
      note "Installing dependencies (apt) ..."
      run_root env DEBIAN_FRONTEND=noninteractive apt-get install -y \
        build-essential cmake pkg-config python3 qt6-base-dev libqscintilla2-qt6-dev
      ;;
    pacman)
      note "Installing dependencies (pacman) ..."
      run_root pacman -S --needed --noconfirm \
        base-devel cmake python qt6-base qscintilla-qt6
      ;;
    dnf)
      note "Installing dependencies (dnf) ..."
      run_root dnf install -y \
        gcc-c++ make cmake python3 qt6-qtbase-devel qscintilla-qt6-devel
      ;;
    zypper)
      note "Installing dependencies (zypper) ..."
      run_root zypper --non-interactive install \
        gcc-c++ make cmake python3 qt6-base-devel qscintilla-qt6-devel
      ;;
    none)
      die "No known package manager found. Please install:
  a C++17 compiler, cmake, pkg-config, Python 3, Qt6 (Widgets) and QScintilla for Qt6."
      ;;
  esac
}

add_source_file() {
  local src="$1" rel="$2" mode="$3"
  [ -f "$src" ] && [ ! -L "$src" ] || die "Source is not a regular file: $src"
  valid_relative_path "$rel" || die "Invalid installation path: $rel"
  SOURCE_FILES+=("$src")
  REL_PATHS+=("$rel")
  FILE_MODES+=("$mode")
}

preflight_files() {
  local i src rel dst current new
  NEW_HASHES=()
  for i in "${!SOURCE_FILES[@]}"; do
    src="${SOURCE_FILES[$i]}"
    rel="${REL_PATHS[$i]}"
    dst="$PREFIX/$rel"
    new="$(hash_file "$src")"
    NEW_HASHES["$rel"]="$new"
    assert_safe_destination "$rel"
    if [ -e "$dst" ] && [ ! -f "$dst" ]; then
      die "Refusing to overwrite non-regular file: $dst"
    fi
    [ -e "$dst" ] || continue
    current="$(hash_file "$dst")"
    if [ "$current" = "$new" ]; then
      note "Already current: $dst"
      continue
    fi
    if [ -n "${OLD_HASHES[$rel]+present}" ]; then
      [ "$current" = "${OLD_HASHES[$rel]}" ] \
        || die "File changed since installation; refusing to overwrite: $dst"
    elif [ "$MIGRATE_LEGACY" -ne 1 ]; then
      die "Foreign pre-manifest file: $dst (verify it, then use --migrate-legacy)"
    else
      note "Adopting verified legacy file: $dst"
    fi
  done
}

try_install_file() {
  local src="$1" dst="$2" mode="$3"
  local rel="${dst#"$PREFIX"/}"
  assert_safe_destination "$rel"
  if install -D -m "$mode" -- "$src" "$dst" 2> /dev/null; then
    note "Installed: $dst"
  else
    run_root install -D -m "$mode" -- "$src" "$dst"
    note "Installed: $dst"
  fi
}

remove_file_if_writable() {
  local f="$1"
  if rm -f -- "$f" 2> /dev/null; then
    note "Removed: $f"
  else
    run_root rm -f -- "$f"
    note "Removed: $f"
  fi
}

remove_owned_file() {
  local rel="$1" expected="$2" dst="$PREFIX/$1" current
  assert_safe_destination "$rel"
  if [ ! -e "$dst" ] && [ ! -L "$dst" ]; then
    return 0
  fi
  if [ -L "$dst" ] || [ ! -f "$dst" ]; then
    note "Preserved foreign/non-regular file: $dst"
    return 0
  fi
  current="$(hash_file "$dst")"
  if [ "$current" != "$expected" ]; then
    note "Preserved modified file: $dst"
    return 0
  fi
  remove_file_if_writable "$dst"
}

cleanup_obsolete_files() {
  local rel dst current
  for rel in "${!OLD_HASHES[@]}"; do
    [ -z "${NEW_HASHES[$rel]+present}" ] || continue
    assert_safe_destination "$rel"
    dst="$PREFIX/$rel"
    if [ -f "$dst" ] && [ ! -L "$dst" ]; then
      current="$(hash_file "$dst")"
      if [ "$current" = "${OLD_HASHES[$rel]}" ]; then
        remove_file_if_writable "$dst"
        continue
      fi
    fi
    if [ -e "$dst" ] || [ -L "$dst" ]; then
      note "Preserved obsolete or modified file: $dst"
    fi
  done
}

write_manifest() {
  local temporary rel
  temporary="$(mktemp "${TMPDIR:-/tmp}/npplx-manifest-XXXXXX")"
  for rel in "${!NEW_HASHES[@]}"; do
    printf '%s  %s\n' "${NEW_HASHES[$rel]}" "$rel"
  done | sort -k2,2 > "$temporary"
  try_install_file "$temporary" "$PREFIX/$MANIFEST_REL" 644
  rm -f -- "$temporary"
}

rmdir_if_empty() {
  local d="$1"
  [ -d "$d" ] || return 0
  if rmdir -- "$d" 2> /dev/null; then
    return 0
  fi
  if [ ! -w "$d" ]; then
    run_root rmdir -- "$d" 2> /dev/null || true
  fi
}

uninstall() {
  local rel manifest="$PREFIX/$MANIFEST_REL"
  load_manifest
  if [ "$MANIFEST_LOADED" -ne 1 ]; then
    note "No NppLX manifest under $PREFIX; no files removed."
    return 0
  fi
  for rel in "${!OLD_HASHES[@]}"; do
    remove_owned_file "$rel" "${OLD_HASHES[$rel]}"
  done
  remove_file_if_writable "$manifest"
  rmdir_if_empty "$PREFIX/share/npplx/compat"
  rmdir_if_empty "$PREFIX/share/npplx/i18n"
  rmdir_if_empty "$PREFIX/share/npplx"
  if command -v update-desktop-database > /dev/null 2>&1 \
     && [ -d "$PREFIX/share/applications" ]; then
    update-desktop-database "$PREFIX/share/applications" 2> /dev/null || true
  fi
  note "Uninstall complete for $PREFIX. Modified and foreign files were preserved."
}

main() {
  normalize_prefix
  case "${1:-}" in
    --uninstall)
      [ "$#" -eq 1 ] || die "--uninstall takes no additional arguments"
      uninstall
      return 0
      ;;
    --migrate-legacy)
      MIGRATE_LEGACY=1
      shift
      [ "$#" -eq 0 ] || die "Unknown option: $1"
      ;;
    "")
      ;;
    *)
      die "Unknown option: $1 (allowed: --migrate-legacy, --uninstall)"
      ;;
  esac

  [ -f "$SCRIPT_DIR/main.cpp" ] || die "main.cpp not found (run the script from the project root)."
  [ -f "$SCRIPT_DIR/CMakeLists.txt" ] || die "CMakeLists.txt not found."
  [ -w "$SCRIPT_DIR" ] || die "Source directory is not writable: $SCRIPT_DIR"

  load_manifest
  if deps_missing; then
    deps_install
    deps_missing && die "Dependencies still incomplete after installation."
  else
    note "Dependencies are already present."
  fi

  note "Configuring and building NppLX (Release) ..."
  cmake -S "$SCRIPT_DIR" -B "$SCRIPT_DIR/build" -DCMAKE_BUILD_TYPE=Release > /dev/null
  cmake --build "$SCRIPT_DIR/build" -j "$(nproc 2> /dev/null || echo 2)"

  add_source_file "$SCRIPT_DIR/build/npplx" "bin/npplx" 755
  add_source_file "$SCRIPT_DIR/compat/npplx-notepadpp.py" "bin/npplx-notepadpp" 755
  add_source_file "$SCRIPT_DIR/compat/install-notepadpp-wine.sh" \
    "share/npplx/compat/install-notepadpp-wine.sh" 755
  add_source_file "$SCRIPT_DIR/compat/install-nppambience-wine.sh" \
    "share/npplx/compat/install-nppambience-wine.sh" 755
  add_source_file "$SCRIPT_DIR/compat/README.md" "share/npplx/compat/README.md" 644
  if [ -f "$SCRIPT_DIR/assets/npplx.svg" ]; then
    add_source_file "$SCRIPT_DIR/assets/npplx.svg" \
      "share/icons/hicolor/scalable/apps/npplx.svg" 644
  fi
  if [ -f "$SCRIPT_DIR/assets/npplx.desktop" ]; then
    add_source_file "$SCRIPT_DIR/assets/npplx.desktop" \
      "share/applications/npplx.desktop" 644
  fi
  local src
  if [ -d "$SCRIPT_DIR/i18n" ]; then
    for src in "$SCRIPT_DIR"/i18n/*.json; do
      [ -e "$src" ] || continue
      add_source_file "$src" "share/npplx/i18n/$(basename "$src")" 644
    done
  fi
  if [ -f "$SCRIPT_DIR/i18n/LANGPACKS.md" ]; then
    add_source_file "$SCRIPT_DIR/i18n/LANGPACKS.md" \
      "share/npplx/i18n/LANGPACKS.md" 644
  fi

  preflight_files
  local i
  for i in "${!SOURCE_FILES[@]}"; do
    try_install_file "${SOURCE_FILES[$i]}" "$PREFIX/${REL_PATHS[$i]}" "${FILE_MODES[$i]}"
  done
  cleanup_obsolete_files
  write_manifest
  if command -v update-desktop-database > /dev/null 2>&1 \
     && [ -d "$PREFIX/share/applications" ]; then
    update-desktop-database "$PREFIX/share/applications" 2> /dev/null || true
  fi
  note "Done. Start with: npplx [file1 file2 ...]"
  note "Ownership manifest: $PREFIX/$MANIFEST_REL"
}

main "$@"
