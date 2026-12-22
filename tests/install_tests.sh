#!/usr/bin/env bash
# The check helper intentionally captures the status of each preceding [[ ... ]]
# condition in a command substitution; there is no intervening command.
# shellcheck disable=SC2319
# Isolated install/uninstall tests. Never installs system packages.
set -euo pipefail
ROOT="${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
TMP="$(mktemp -d /tmp/npplx-install-suite-XXXXXX)"
trap 'rm -rf "$TMP"' EXIT
export XDG_CONFIG_HOME="$TMP/config"
export XDG_DATA_HOME="$TMP/data"
export XDG_CACHE_HOME="$TMP/cache"
mkdir -p "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_CACHE_HOME"
PREFIX="$TMP/prefix"
checks=0
failures=0

check() {
    local condition="$1"
    local message="$2"
    checks=$((checks + 1))
    if [[ "$condition" == "0" ]]; then
        printf 'ok   %s\n' "$message"
    else
        printf 'FAIL %s\n' "$message"
        failures=$((failures + 1))
    fi
}

run_timed() {
    local log="$1"
    shift
    set +e
    timeout 240s "$@" >"$log" 2>&1
    command_rc=$?
    set -e
}

for command in g++ cmake pkg-config install realpath sha256sum python3; do
    if ! command -v "$command" > /dev/null 2>&1; then
        printf 'FAIL benötigtes Kommando fehlt: %s; Systeminstallation wird nicht gestartet\n' "$command"
        exit 1
    fi
done
if ! pkg-config --exists Qt6Widgets Qt6PrintSupport 2> /dev/null; then
    printf 'FAIL Qt6-Entwicklungsdateien fehlen; Systeminstallation wird nicht gestartet\n'
    exit 1
fi
if ! pkg-config --exists Qt6Qscintilla 2> /dev/null \
   && ! pkg-config --exists qscintilla2_qt6 2> /dev/null \
   && ! (ldconfig -p 2> /dev/null | grep -i qscintilla > /dev/null); then
    printf 'FAIL QScintilla fehlt; Systeminstallation wird nicht gestartet\n'
    exit 1
fi

run_timed "$TMP/install.log" env PREFIX="$PREFIX" "$ROOT/install.sh"
check "$([[ $command_rc -eq 0 && $command_rc -ne 124 ]]; echo $?)" "temporäre Installation (rc=$command_rc)"

expected_version="$(sed -n 's/^#define NPPLX_VERSION "\(.*\)"/\1/p' "$ROOT/version.h")"
actual_version="$(timeout 10s "$PREFIX/bin/npplx" --version 2> /dev/null || true)"
check "$([[ "$actual_version" == "NppLX $expected_version" ]]; echo $?)" "installierter Binary meldet Version $expected_version"
launcher_version="$(NPPLX_WINE_ROOT="$TMP/wine-root" timeout 15s "$PREFIX/bin/npplx-notepadpp" --version 2>&1 || true)"
check "$([[ "$launcher_version" == *"npplx-notepadpp 1.1.0"* && "$launcher_version" == *"not installed"* ]]; echo $?)" "Wine-Launcher ist installiert und meldet ohne Portable-Paket ehrlich nicht installiert"
check "$([[ -x "$PREFIX/share/npplx/compat/install-notepadpp-wine.sh" && -x "$PREFIX/share/npplx/compat/install-nppambience-wine.sh" && -f "$PREFIX/share/npplx/compat/README.md" ]]; echo $?)" "Wine-/NppAmbience-Installer und Sicherheitsdokumentation installiert"

source_count="$(find "$ROOT/i18n" -maxdepth 1 -type f -name '*.json' | wc -l)"
installed_count="$(find "$PREFIX/share/npplx/i18n" -maxdepth 1 -type f -name '*.json' 2> /dev/null | wc -l)"
check "$([[ "$source_count" -eq 82 && "$installed_count" -eq "$source_count" ]]; echo $?)" "82 Sprachpakete installiert ($installed_count/$source_count)"
source_fingerprint="$(cd "$ROOT/i18n" && sha256sum ./*.json | sha256sum | cut -d' ' -f1)"
installed_fingerprint="$(cd "$PREFIX/share/npplx/i18n" && sha256sum ./*.json | sha256sum | cut -d' ' -f1)"
check "$([[ "$source_fingerprint" == "$installed_fingerprint" ]]; echo $?)" "installierte JSON-Dateien sind byteidentisch"
check "$([[ -f "$PREFIX/share/npplx/i18n/LANGPACKS.md" ]]; echo $?)" "Sprachpaket-Dokumentation installiert"
check "$([[ -f "$PREFIX/share/npplx/install-manifest.sha256" ]]; echo $?)" "Ownership-Manifest installiert"
check "$(cd "$PREFIX" && sha256sum -c share/npplx/install-manifest.sha256 > /dev/null 2>&1; echo $?)" "Manifest-Hashes stimmen mit allen installierten Dateien überein"

printf '{ "locale": "x-custom" }\n' >"$PREFIX/share/npplx/i18n/custom.json"
mkdir -p "$TMP/source-less"
cp "$ROOT/install.sh" "$TMP/source-less/install.sh"
run_timed "$TMP/uninstall.log" env PREFIX="$PREFIX" "$TMP/source-less/install.sh" --uninstall
check "$([[ $command_rc -eq 0 && $command_rc -ne 124 ]]; echo $?)" "quellunabhängiges Uninstall ohne i18n-Quelldateien (rc=$command_rc)"
check "$([[ ! -e "$PREFIX/bin/npplx" ]]; echo $?)" "Binary entfernt"
check "$([[ ! -e "$PREFIX/bin/npplx-notepadpp" && ! -e "$PREFIX/share/npplx/compat/install-notepadpp-wine.sh" && ! -e "$PREFIX/share/npplx/compat/install-nppambience-wine.sh" ]]; echo $?)" "Wine-Launcher und Installer werden manifestbasiert entfernt"
check "$([[ ! -e "$PREFIX/share/npplx/i18n/de.json" && ! -e "$PREFIX/share/npplx/i18n/en.json" ]]; echo $?)" "mitgelieferte Sprachpakete allein anhand des Manifests entfernt"
check "$([[ ! -e "$PREFIX/share/npplx/i18n/LANGPACKS.md" ]]; echo $?)" "Sprachpaket-Dokumentation entfernt"
check "$([[ -f "$PREFIX/share/npplx/i18n/custom.json" ]]; echo $?)" "fremde custom.json bleibt erhalten"
check "$([[ ! -e "$PREFIX/share/npplx/install-manifest.sha256" ]]; echo $?)" "Manifest nach Deinstallation entfernt"

run_timed "$TMP/reinstall.log" env PREFIX="$PREFIX" "$ROOT/install.sh"
check "$([[ $command_rc -eq 0 ]]; echo $?)" "zweite temporäre Installation"
printf '\n<!-- local modification -->\n' >>"$PREFIX/share/npplx/i18n/de.json"
run_timed "$TMP/modified-uninstall.log" env PREFIX="$PREFIX" "$ROOT/install.sh" --uninstall
check "$([[ $command_rc -eq 0 ]]; echo $?)" "Uninstall mit lokal verändertem Pack"
check "$([[ -f "$PREFIX/share/npplx/i18n/de.json" ]] && grep -q 'local modification' "$PREFIX/share/npplx/i18n/de.json"; echo $?)" "verändertes Owned-Pack wird nicht gelöscht"
check "$([[ ! -e "$PREFIX/share/npplx/i18n/en.json" && ! -e "$PREFIX/bin/npplx" ]]; echo $?)" "unveränderte Owned-Dateien werden trotzdem entfernt"

FOREIGN="$TMP/foreign"
mkdir -p "$FOREIGN/bin"
printf 'foreign-binary\n' >"$FOREIGN/bin/npplx"
run_timed "$TMP/foreign.log" env PREFIX="$FOREIGN" "$ROOT/install.sh"
check "$([[ $command_rc -ne 0 && $command_rc -ne 124 ]]; echo $?)" "Installation verweigert fremde Pre-Manifest-Datei"
check "$([[ $(cat "$FOREIGN/bin/npplx") == foreign-binary ]]; echo $?)" "fremder Binary-Inhalt bleibt unverändert"
check "$([[ ! -e "$FOREIGN/share/applications/npplx.desktop" && ! -e "$FOREIGN/share/npplx/install-manifest.sha256" ]]; echo $?)" "Preflight verhindert partielle Installation"
run_timed "$TMP/migrate.log" env PREFIX="$FOREIGN" "$ROOT/install.sh" --migrate-legacy
check "$([[ $command_rc -eq 0 && -f "$FOREIGN/share/npplx/install-manifest.sha256" ]]; echo $?)" "expliziter Legacy-Migrationspfad erstellt Manifest"
migrated_version="$(timeout 10s "$FOREIGN/bin/npplx" --version 2>/dev/null || true)"
check "$([[ "$migrated_version" == "NppLX $expected_version" ]]; echo $?)" "Migration ersetzt verifizierte Altdatei durch aktuelle Version"

icon_rel="share/icons/hicolor/scalable/apps/npplx.svg"
icon_dst="$FOREIGN/$icon_rel"
printf 'old-owned-icon\n' >"$icon_dst"
old_icon_hash="$(sha256sum "$icon_dst" | cut -d' ' -f1)"
awk -v rel="$icon_rel" -v hash="$old_icon_hash" 'BEGIN { OFS="  " } $2 == rel { $1=hash } { print $1, $2 }' \
    "$FOREIGN/share/npplx/install-manifest.sha256" >"$TMP/updated-manifest"
cp "$TMP/updated-manifest" "$FOREIGN/share/npplx/install-manifest.sha256"
run_timed "$TMP/allowed-update.log" env PREFIX="$FOREIGN" "$ROOT/install.sh"
check "$([[ $command_rc -eq 0 ]]; echo $?)" "Update erlaubt Überschreiben bei passendem altem Manifest-Hash"
check "$(cmp -s "$ROOT/assets/npplx.svg" "$icon_dst"; echo $?)" "erlaubtes Update installiert nachweislich den neuen Dateiinhalt"

SYMLINK="$TMP/symlink"
mkdir -p "$SYMLINK/bin"
printf 'victim\n' >"$TMP/victim"
ln -s "$TMP/victim" "$SYMLINK/bin/npplx"
run_timed "$TMP/symlink.log" env PREFIX="$SYMLINK" "$ROOT/install.sh"
check "$([[ $command_rc -ne 0 && $command_rc -ne 124 ]]; echo $?)" "Installation verweigert Symlink-Ziel"
check "$([[ $(cat "$TMP/victim") == victim && -L "$SYMLINK/bin/npplx" ]]; echo $?)" "Symlink und sein Ziel bleiben unverändert"

PARENT="$TMP/parent"
PARENT_TARGET="$TMP/parent-target"
mkdir -p "$PARENT" "$PARENT_TARGET"
printf 'parent-victim\n' >"$PARENT_TARGET/npplx"
ln -s "$PARENT_TARGET" "$PARENT/bin"
run_timed "$TMP/parent-symlink.log" env PREFIX="$PARENT" "$ROOT/install.sh"
check "$([[ $command_rc -ne 0 && $command_rc -ne 124 ]] && grep -q 'symlink in installation path' "$TMP/parent-symlink.log"; echo $?)" "Installation verweigert Symlink in übergeordnetem Zielverzeichnis"
check "$([[ $(cat "$PARENT_TARGET/npplx") == parent-victim && ! -e "$PARENT/share/npplx/install-manifest.sha256" ]]; echo $?)" "Parent-Symlink verursacht weder Write-through noch partielle Installation"

GUARDED="$TMP/guarded"
run_timed "$TMP/guarded-install.log" env PREFIX="$GUARDED" "$ROOT/install.sh"
check "$([[ $command_rc -eq 0 ]]; echo $?)" "Installation für Update-/Manifest-Angriffe"
printf '\nlocal-change\n' >>"$GUARDED/share/npplx/i18n/de.json"
run_timed "$TMP/guarded-update.log" env PREFIX="$GUARDED" "$ROOT/install.sh"
check "$([[ $command_rc -ne 0 && $command_rc -ne 124 ]]; echo $?)" "Update verweigert veränderte Owned-Datei"
check "$(grep -q 'local-change' "$GUARDED/share/npplx/i18n/de.json"; echo $?)" "verändertes Pack übersteht verweigertes Update"
printf '%s  ../../victim\n' "$(sha256sum "$TMP/victim" | cut -d' ' -f1)" >>"$GUARDED/share/npplx/install-manifest.sha256"
run_timed "$TMP/tampered.log" env PREFIX="$GUARDED" "$ROOT/install.sh" --uninstall
check "$([[ $command_rc -ne 0 ]]; echo $?)" "Manifest mit Pfad-Traversal wird abgelehnt"
check "$([[ -f "$GUARDED/bin/npplx" && $(cat "$TMP/victim") == victim ]]; echo $?)" "abgelehntes Manifest löscht weder Owned- noch FremdDateien"
sed -i 's|\.\./\.\./victim|share/npplx/i18n/sub/de.json|' "$GUARDED/share/npplx/install-manifest.sha256"
run_timed "$TMP/nested-manifest.log" env PREFIX="$GUARDED" "$ROOT/install.sh" --uninstall
check "$([[ $command_rc -ne 0 ]] && grep -q 'Unsafe path in manifest: share/npplx/i18n/sub/de.json' "$TMP/nested-manifest.log"; echo $?)" "Manifest akzeptiert keine verschachtelten i18n-Pfade"

NO_MANIFEST="$TMP/no-manifest"
mkdir -p "$NO_MANIFEST/bin"
printf 'keep\n' >"$NO_MANIFEST/bin/npplx"
run_timed "$TMP/no-manifest.log" env NPPLX_PREFIXES="$NO_MANIFEST" "$ROOT/uninstall.sh"
check "$([[ $command_rc -eq 0 && $(cat "$NO_MANIFEST/bin/npplx") == keep ]]; echo $?)" "uninstall.sh entfernt ohne Manifest keine Alt-/FremdDateien"

mkdir -p "$TMP/purge-project"
cp "$ROOT/uninstall.sh" "$ROOT/install.sh" "$TMP/purge-project/"
run_timed "$TMP/purge.log" env NPPLX_PREFIXES="$TMP/empty" NPPLX_PURGE_CONFIRM=DELETE "$TMP/purge-project/uninstall.sh" --purge
check "$([[ $command_rc -ne 0 && -f "$TMP/purge-project/uninstall.sh" ]] && grep -q 'only allowed below' "$TMP/purge.log"; echo $?)" "Purge-Pfadguard verweigert /tmp nachweislich vor Marker-Prüfung und Löschung"

printf '\n==== INSTALL: %d Checks, %d Fehler ====\n' "$checks" "$failures"
[[ $failures -eq 0 ]]
