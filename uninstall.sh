#!/usr/bin/env bash
# NppLX uninstaller: removes only files recorded in each installation manifest.
# Modified files, foreign files, symlinks and Debian-package files are preserved.
#
# Usage:
#   ./uninstall.sh           uninstall from ~/.local, /usr/local and /usr
#   NPPLX_PREFIXES=/opt/npplx ./uninstall.sh
#                            override the colon-separated prefix list
#   NPPLX_PURGE_CONFIRM=DELETE ./uninstall.sh --purge
#                            additionally delete this verified Git working tree
#                            (only below $HOME, never the home directory itself)
#
# The manifest makes pack removal independent of the current source i18n files.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
PURGE=0

note() { printf '==> %s\n' "$*"; }
die() { printf 'Error: %s\n' "$*" >&2; exit 1; }

case "${1:-}" in
  "") ;;
  --purge)
    [ "$#" -eq 1 ] || die "--purge takes no additional arguments"
    PURGE=1
    ;;
  *) die "unknown option: $1 (allowed: --purge)" ;;
esac

if [ "$PURGE" -eq 1 ]; then
  [ "${NPPLX_PURGE_CONFIRM:-}" = "DELETE" ] \
    || die "--purge requires NPPLX_PURGE_CONFIRM=DELETE"
  [ "$SCRIPT_DIR" != "$HOME" ] \
    || die "--purge refused for home directory itself"
  case "$SCRIPT_DIR" in
    "$HOME"/*) ;;
    *) die "--purge is only allowed below $HOME: $SCRIPT_DIR" ;;
  esac
  for marker in main.cpp CMakeLists.txt npplx_languages.h install.sh uninstall.sh; do
    [ -f "$SCRIPT_DIR/$marker" ] && [ ! -L "$SCRIPT_DIR/$marker" ] \
      || die "--purge refused: project marker missing or symlink: $marker"
  done
  [ -d "$SCRIPT_DIR/.git" ] \
    || die "--purge refused: $SCRIPT_DIR is not a Git working tree"
fi

[ -f "$SCRIPT_DIR/install.sh" ] || die "install.sh is required for manifest-based uninstall"
PREFIXES="${NPPLX_PREFIXES:-$HOME/.local:/usr/local:/usr}"
IFS=':' read -r -a prefix_list <<< "$PREFIXES"
for prefix in "${prefix_list[@]}"; do
  [ -n "$prefix" ] || continue
  PREFIX="$prefix" "$SCRIPT_DIR/install.sh" --uninstall
done

if [ "$PURGE" -eq 1 ]; then
  note "Removing verified project directory: $SCRIPT_DIR"
  cd /
  rm -rf --one-file-system -- "$SCRIPT_DIR"
fi

note "Uninstall complete."
