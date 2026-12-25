#!/usr/bin/env bash
# The check helper intentionally captures each preceding condition's status;
# no command intervenes before echo reports it.
# shellcheck disable=SC2319
# Process-level CLI/PDF tests with a hard timeout for every invocation.
set -euo pipefail
BIN="${1:?Usage: cli_tests.sh /path/to/npplx}"
TMP="$(mktemp -d /tmp/npplx-cli-tests-XXXXXX)"
trap 'rm -rf "$TMP"' EXIT
export XDG_CONFIG_HOME="$TMP/config"
export XDG_DATA_HOME="$TMP/data"
export XDG_CACHE_HOME="$TMP/cache"
mkdir -p "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_CACHE_HOME"
export QT_QPA_PLATFORM=offscreen
# Avoid blocking on desktop IBus/D-Bus in headless CLI tests.
export DBUS_SESSION_BUS_ADDRESS=""
export QT_IM_MODULE=""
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

run_expect() {
    local expected="$1"
    local message="$2"
    shift 2
    set +e
    timeout 15s "$@" >"$TMP/stdout" 2>"$TMP/stderr"
    local rc=$?
    set -e
    check "$([[ $rc -eq $expected && $rc -ne 124 ]]; echo $?)" "$message (rc=$rc, erwartet=$expected)"
}

check_pdf() {
    local path="$1"
    local message="$2"
    check "$([[ -s "$path" && "$(head -c 5 "$path")" == "%PDF-" ]]; echo $?)" "$message: Signatur und Groesse"
    set +e
    timeout 15s qpdf --check "$path" >"$TMP/qpdf-out" 2>"$TMP/qpdf-err"
    local rc=$?
    set -e
    check "$([[ $rc -eq 0 ]]; echo $?)" "$message: qpdf --check"
}

run_expect 0 "CLI --version" "$BIN" --version
check "$(grep -Eq '^NppLX [0-9]+\.[0-9]+\.[0-9]+$' "$TMP/stdout"; echo $?)" "Versionsausgabe ist maschinenlesbar"
run_expect 0 "CLI --help" "$BIN" --help
check "$(grep -q -- '--to-pdf' "$TMP/stdout"; echo $?)" "Hilfe erklaert PDF-Modus"
run_expect 2 "CLI Options mit Zusatzargument oeffnen keine GUI" "$BIN" --version extra
run_expect 2 "CLI --plain ohne PDF-Modus wird abgelehnt" "$BIN" --plain

run_expect 2 "CLI ohne Eingabe meldet Verwendung" "$BIN" --to-pdf
check "$(grep -q 'Verwendung' "$TMP/stderr"; echo $?)" "CLIUsage steht auf stderr"
run_expect 2 "CLI weist unbekannte Option ab" "$BIN" --to-pdf --unknown "$TMP/x.md"
check "$(grep -q 'Unbekannte Option' "$TMP/stderr"; echo $?)" "Unbekannte Option wird benannt"

printf '# Titel\n' >"$TMP/input.md"
cp "$TMP/input.md" "$TMP/original.md"
run_expect 2 "CLI verweigert identische Ein-/Ausgabe" "$BIN" --to-pdf "$TMP/input.md" "$TMP/input.md"
check "$(cmp -s "$TMP/input.md" "$TMP/original.md"; echo $?)" "Eingabe blieb bei verweigertem Export unveraendert"
run_expect 2 "CLI verweigert kanonisch identische Ein-/Ausgabe" "$BIN" --to-pdf "$TMP/input.md" "$TMP/./input.md"
check "$(cmp -s "$TMP/input.md" "$TMP/original.md"; echo $?)" "Eingabe blieb bei kanonischer Identitaet unveraendert"
ln -s "$TMP/input.md" "$TMP/symlink.pdf"
run_expect 2 "CLI verweigert PDF-Symlink" "$BIN" --to-pdf "$TMP/input.md" "$TMP/symlink.pdf"
check "$(cmp -s "$TMP/input.md" "$TMP/original.md" && [[ -L "$TMP/symlink.pdf" ]]; echo $?)" "Symlink-Ziel und Link bleiben unveraendert"
printf 'ANDERES-ZIEL\n' >"$TMP/other.txt"
cp "$TMP/other.txt" "$TMP/other-original.txt"
ln -s "$TMP/other.txt" "$TMP/other.pdf"
run_expect 2 "CLI verweigert Symlink auf fremdes Ziel" "$BIN" --to-pdf "$TMP/input.md" "$TMP/other.pdf"
check "$(cmp -s "$TMP/other.txt" "$TMP/other-original.txt"; echo $?)" "Fremdes Symlink-Ziel bleibt unveraendert"
cp "$TMP/input.md" "$TMP/hardlink-input.md"
cp "$TMP/hardlink-input.md" "$TMP/hardlink-original.md"
ln "$TMP/hardlink-input.md" "$TMP/hardlink.pdf"
run_expect 0 "CLI Hardlink-Ausgabe wird atomar ersetzt" "$BIN" --to-pdf "$TMP/hardlink-input.md" "$TMP/hardlink.pdf"
check "$(cmp -s "$TMP/hardlink-input.md" "$TMP/hardlink-original.md"; echo $?)" "Hardlink-Eingabe bleibt unveraendert"
check_pdf "$TMP/hardlink.pdf" "Hardlink-PDF"
run_expect 2 "CLI weist zu viele Positionsargumente ab" "$BIN" --to-pdf a b c

printf '# Titel\n\nText **fett** und [Link](https://example.com/_a_/b).\n' >"$TMP/document.md"
run_expect 0 "Markdown zu PDF" "$BIN" --to-pdf "$TMP/document.md" "$TMP/document.pdf"
check_pdf "$TMP/document.pdf" "Markdown-PDF"
timeout 15s pdftotext "$TMP/document.pdf" "$TMP/document.txt"
check "$(grep -q 'Titel' "$TMP/document.txt"; echo $?)" "PDF enthaelt Ueberschrift"
check "$(grep -q 'fett' "$TMP/document.txt"; echo $?)" "PDF enthaelt formatierten Text"

run_expect 0 "Standard-Ziel neben der Eingabedatei" "$BIN" --to-pdf "$TMP/document.md"
check_pdf "$TMP/document.pdf" "Standard-Ziel-PDF"
printf 'alter Inhalt' >"$TMP/document.pdf"
run_expect 0 "Vorhandene PDF wird atomar ersetzt" "$BIN" --to-pdf "$TMP/document.md" "$TMP/document.pdf"
check_pdf "$TMP/document.pdf" "Ersetztes PDF"

printf '# Klartext' >"$TMP/plain.md"
run_expect 0 "Plain-Modus bei Markdown" "$BIN" --to-pdf "$TMP/plain.md" "$TMP/plain.pdf" --plain
check_pdf "$TMP/plain.pdf" "Plain-PDF"
timeout 15s pdftotext "$TMP/plain.pdf" "$TMP/plain.txt"
check "$(grep -q '# Klartext' "$TMP/plain.txt"; echo $?)" "Plain-Modus enthaelt Markdown-Marker als Text"

python3 - "$TMP" <<'PY'
from pathlib import Path
import sys
root = Path(sys.argv[1])
root.joinpath('utf16le.txt').write_bytes(b'\xff\xfe' + 'Grüße UTF16\n'.encode('utf-16-le'))
root.joinpath('utf16be.txt').write_bytes(b'\xfe\xff' + 'Grüße UTF16\n'.encode('utf-16-be'))
unicode_text = 'Grüße Unicode\n'
root.joinpath('utf32le.txt').write_bytes(b'\xff\xfe\x00\x00' + unicode_text.encode('utf-32-le'))
root.joinpath('utf32be.txt').write_bytes(b'\x00\x00\xfe\xff' + unicode_text.encode('utf-32-be'))
root.joinpath('utf16le-nobom.txt').write_bytes(unicode_text.encode('utf-16-le'))
root.joinpath('utf32le-nobom.txt').write_bytes(unicode_text.encode('utf-32-le'))
root.joinpath('latin1.txt').write_bytes(b'Latin1 \xe4\n')
root.joinpath('binary.bin').write_bytes(b'abc\x00def\n')
with root.joinpath('many.txt').open('w') as f:
    for i in range(5000):
        f.write(f'Zeile {i} mit ausreichend Text fuer einen Seitenumbruch\n')
with root.joinpath('huge.txt').open('wb') as f:
    f.truncate(64 * 1024 * 1024 + 1)
PY

run_expect 0 "UTF-16LE zu PDF" "$BIN" --to-pdf "$TMP/utf16le.txt" "$TMP/utf16le.pdf"
check_pdf "$TMP/utf16le.pdf" "UTF16LE-PDF"
timeout 15s pdftotext "$TMP/utf16le.pdf" "$TMP/utf16le.txt.out"
check "$(grep -q 'Grüße UTF16' "$TMP/utf16le.txt.out"; echo $?)" "UTF16LE-Text bleibt erhalten"
run_expect 0 "UTF-16BE zu PDF" "$BIN" --to-pdf "$TMP/utf16be.txt" "$TMP/utf16be.pdf"
check_pdf "$TMP/utf16be.pdf" "UTF16BE-PDF"
timeout 15s pdftotext "$TMP/utf16be.pdf" "$TMP/utf16be.txt.out"
check "$(grep -q 'Grüße UTF16' "$TMP/utf16be.txt.out"; echo $?)" "UTF16BE-Text bleibt erhalten"

for name in utf32le utf32be utf16le-nobom utf32le-nobom; do
    run_expect 0 "$name zu PDF" "$BIN" --to-pdf "$TMP/$name.txt" "$TMP/$name.pdf"
    check_pdf "$TMP/$name.pdf" "$name-PDF"
    timeout 15s pdftotext "$TMP/$name.pdf" "$TMP/$name.txt.out"
    check "$(grep -q 'Grüße Unicode' "$TMP/$name.txt.out"; echo $?)" "$name-Text bleibt erhalten"
done

run_expect 0 "Latin-1-Fallback zu PDF" "$BIN" --to-pdf "$TMP/latin1.txt" "$TMP/latin1.pdf"
check_pdf "$TMP/latin1.pdf" "Latin1-PDF"
run_expect 0 "Binary-Eingabe terminiert kontrollierbar" "$BIN" --to-pdf "$TMP/binary.bin" "$TMP/binary.pdf"
check_pdf "$TMP/binary.pdf" "Binary-PDF"
run_expect 0 "Mehrseiten-PDF" "$BIN" --to-pdf "$TMP/many.txt" "$TMP/many.pdf"
check_pdf "$TMP/many.pdf" "Mehrseiten-PDF"
pages="$(pdfinfo "$TMP/many.pdf" | awk '/^Pages:/ {print $2}')"
check "$([[ "${pages:-0}" -gt 1 ]]; echo $?)" "Mehrseiten-PDF hat mehrere Seiten"

run_expect 1 "Dateigroessenlimit wird gemeldet" "$BIN" --to-pdf "$TMP/huge.txt" "$TMP/huge.pdf"
check "$(grep -q '64 MiB' "$TMP/stderr"; echo $?)" "Limit-Fehler nennt 64 MiB"
check "$([[ ! -e "$TMP/huge.pdf" ]]; echo $?)" "Uebergrosse Eingabe erzeugt kein PDF"
run_expect 1 "PDF-Schreibfehler wird gemeldet" "$BIN" --to-pdf "$TMP/document.md" "$TMP/missing/out.pdf"
check "$(grep -q 'Fehler' "$TMP/stderr"; echo $?)" "PDF-Schreibfehler steht auf stderr"

printf '\n==== CLI: %d Checks, %d Fehler ====\n' "$checks" "$failures"
[[ $failures -eq 0 ]]
