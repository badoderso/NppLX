#!/usr/bin/env bash
# Baut und fuehrt den NppLX-Funktionstest headless aus.
# CXXFLAGS kann zusaetzliche einfache Compiler-Flags enthalten.
set -euo pipefail
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(dirname "$DIR")"
OUT="$DIR/build"
mkdir -p "$OUT"

# Isolate every child process, including QSettings::NativeFormat users and
# standalone CLI/install invocations, from the developer's real configuration.
TEST_RUNTIME="$(mktemp -d /tmp/npplx-test-runtime-XXXXXX)"
trap 'rm -rf -- "$TEST_RUNTIME"' EXIT
export XDG_CONFIG_HOME="$TEST_RUNTIME/config"
export XDG_DATA_HOME="$TEST_RUNTIME/data"
export XDG_CACHE_HOME="$TEST_RUNTIME/cache"
mkdir -p "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_CACHE_HOME"

printf 'NppLX-Testlauf (UTC): %s\n' "$(date -u +'%Y-%m-%dT%H:%M:%SZ')"
printf 'CXXFLAGS=%s\n' "${CXXFLAGS:-}"
printf 'ASAN_OPTIONS=%s\n' "${ASAN_OPTIONS:-}"
printf 'UBSAN_OPTIONS=%s\n' "${UBSAN_OPTIONS:-}"
printf 'LSAN_OPTIONS=%s\n' "${LSAN_OPTIONS:-}"
g++ --version | sed -n '1p'

SCRIPT_FILES=(
    "$ROOT/install.sh"
    "$ROOT/uninstall.sh"
    "$ROOT/compat/install-notepadpp-wine.sh"
    "$ROOT/compat/install-nppambience-wine.sh"
    "$ROOT/compat/test_wine_integration.sh"
    "$ROOT/compat/test_ambience_integration.sh"
    "$DIR/run_tests.sh"
    "$DIR/cli_tests.sh"
    "$DIR/install_tests.sh"
)
for script in "${SCRIPT_FILES[@]}"; do
    bash -n "$script"
done
printf 'OK: bash -n für %d Skripte\n' "${#SCRIPT_FILES[@]}"
if command -v shellcheck > /dev/null 2>&1; then
    shellcheck -x "${SCRIPT_FILES[@]}"
    printf 'OK: shellcheck für %d Skripte\n' "${#SCRIPT_FILES[@]}"
else
    printf 'INFO: shellcheck nicht installiert; Prüfung übersprungen.\n'
fi
if git -C "$ROOT" rev-parse --is-inside-work-tree > /dev/null 2>&1; then
    git -C "$ROOT" diff --check
    printf 'OK: git diff --check\n'
fi

QSCI_CFLAGS=""
QSCI_LIBS=""
for package in Qt6Qscintilla qscintilla2_qt6; do
    if pkg-config --exists "$package"; then
        QSCI_CFLAGS="$(pkg-config --cflags "$package")"
        QSCI_LIBS="$(pkg-config --libs "$package")"
        break
    fi
done
if [[ -z "$QSCI_LIBS" ]]; then
    QSCI_LIBS="-lqscintilla2_qt6"
fi

# Flags are intentionally word-split into compiler arguments.
# shellcheck disable=SC2046,SC2086
g++ ${CXXFLAGS:-} -std=c++17 -fPIC -O1 -g \
    "$DIR/functional_test.cpp" \
    "$ROOT/i18n.cpp" \
    -I"$ROOT" \
    $(pkg-config --cflags Qt6Widgets Qt6PrintSupport) \
    $QSCI_CFLAGS \
    -I/usr/include/x86_64-linux-gnu/qt6/Qsci \
    $(pkg-config --libs Qt6Widgets Qt6PrintSupport) \
    $QSCI_LIBS \
    -o "$OUT/functional_test"

# shellcheck disable=SC2046,SC2086
g++ ${CXXFLAGS:-} -std=c++17 -fPIC -O1 -g \
    "$DIR/regression_test.cpp" \
    "$ROOT/i18n.cpp" \
    -I"$ROOT" \
    $(pkg-config --cflags Qt6Widgets Qt6PrintSupport) \
    $QSCI_CFLAGS \
    -I/usr/include/x86_64-linux-gnu/qt6/Qsci \
    $(pkg-config --libs Qt6Widgets Qt6PrintSupport) \
    $QSCI_LIBS \
    -o "$OUT/regression_test"

# shellcheck disable=SC2046,SC2086
g++ ${CXXFLAGS:-} -std=c++17 -fPIC -O1 -g \
    "$DIR/i18n_search_test.cpp" \
    "$ROOT/i18n.cpp" \
    -I"$ROOT" \
    $(pkg-config --cflags Qt6Widgets Qt6PrintSupport) \
    $QSCI_CFLAGS \
    -I/usr/include/x86_64-linux-gnu/qt6/Qsci \
    $(pkg-config --libs Qt6Widgets Qt6PrintSupport) \
    $QSCI_LIBS \
    -o "$OUT/i18n_search_test"

# shellcheck disable=SC2046,SC2086
g++ ${CXXFLAGS:-} -std=c++17 -fPIC -O1 -g \
    "$ROOT/main.cpp" \
    "$ROOT/i18n.cpp" \
    -I"$ROOT" \
    $(pkg-config --cflags Qt6Widgets Qt6PrintSupport) \
    $QSCI_CFLAGS \
    -I/usr/include/x86_64-linux-gnu/qt6/Qsci \
    $(pkg-config --libs Qt6Widgets Qt6PrintSupport) \
    $QSCI_LIBS \
    -o "$OUT/npplx"

# shellcheck disable=SC2046,SC2086
g++ ${CXXFLAGS:-} -std=c++17 -fPIC -O1 -g \
    "$DIR/ui_design_test.cpp" \
    "$ROOT/i18n.cpp" \
    -I"$ROOT" \
    $(pkg-config --cflags Qt6Widgets Qt6PrintSupport) \
    $QSCI_CFLAGS \
    -I/usr/include/x86_64-linux-gnu/qt6/Qsci \
    $(pkg-config --libs Qt6Widgets Qt6PrintSupport) \
    $QSCI_LIBS \
    -o "$OUT/ui_design_test"

# shellcheck disable=SC2046,SC2086
g++ ${CXXFLAGS:-} -std=c++17 -fPIC -O1 -g \
    "$DIR/search_regression_test.cpp" \
    "$ROOT/i18n.cpp" \
    -I"$ROOT" \
    $(pkg-config --cflags Qt6Widgets Qt6PrintSupport) \
    $QSCI_CFLAGS \
    -I/usr/include/x86_64-linux-gnu/qt6/Qsci \
    $(pkg-config --libs Qt6Widgets Qt6PrintSupport) \
    $QSCI_LIBS \
    -o "$OUT/search_regression_test"

# shellcheck disable=SC2046,SC2086
g++ ${CXXFLAGS:-} -std=c++17 -fPIC -O1 -g \
    "$DIR/i18n_loader_regression_test.cpp" \
    "$ROOT/i18n.cpp" \
    -I"$ROOT" \
    $(pkg-config --cflags --libs Qt6Core) \
    -o "$OUT/i18n_loader_regression_test"

TEST_BINARIES=(
    "$OUT/npplx"
    "$OUT/functional_test"
    "$OUT/regression_test"
    "$OUT/i18n_search_test"
    "$OUT/ui_design_test"
    "$OUT/search_regression_test"
    "$OUT/i18n_loader_regression_test"
)
printf 'Test-Binary SHA-256:\n'
sha256sum "${TEST_BINARIES[@]}"
if [[ "${CXXFLAGS:-}" == *"-fsanitize=address,undefined"* ]]; then
    printf 'Sanitizer-Linkage:\n'
    for binary in "${TEST_BINARIES[@]}"; do
        linkage="$(ldd "$binary")"
        if ! grep -q 'libasan' <<<"$linkage" || ! grep -q 'libubsan' <<<"$linkage"; then
            printf 'FAIL: Sanitizer-Runtime fehlt in %s\n' "$binary" >&2
            exit 1
        fi
        printf '%s\n' "$binary"
        grep -E 'libasan|libubsan' <<<"$linkage"
    done
    printf 'OK: ASan/UBSan-Runtime in allen %d C++-Binaries nachweisbar\n' "${#TEST_BINARIES[@]}"
fi

QT_QPA_PLATFORM=offscreen timeout "${NPPLX_TEST_TIMEOUT:-240}s" "$OUT/functional_test"
QT_QPA_PLATFORM=offscreen timeout "${NPPLX_TEST_TIMEOUT:-240}s" "$OUT/regression_test"
QT_QPA_PLATFORM=offscreen timeout "${NPPLX_TEST_TIMEOUT:-240}s" "$OUT/i18n_search_test"
QT_QPA_PLATFORM=offscreen timeout "${NPPLX_TEST_TIMEOUT:-240}s" "$OUT/ui_design_test"
QT_QPA_PLATFORM=offscreen timeout "${NPPLX_TEST_TIMEOUT:-240}s" "$OUT/search_regression_test"
timeout "${NPPLX_TEST_TIMEOUT:-240}s" "$OUT/i18n_loader_regression_test"
python3 "$ROOT/i18n/extract_keys.py" --check
python3 "$ROOT/i18n/validate_packs.py"
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/compat/test_compat.py"
bash "$DIR/cli_tests.sh" "$OUT/npplx"
timeout "${NPPLX_TEST_TIMEOUT:-240}s" bash "$DIR/install_tests.sh" "$ROOT"
if [[ "${NPPLX_TEST_WINE:-0}" == "1" ]]; then
    bash "$ROOT/compat/test_wine_integration.sh"
else
    printf 'INFO: Wine-Integrationstest übersprungen (NPPLX_TEST_WINE=1 aktiviert ihn).\n'
fi
if [[ "${NPPLX_TEST_AMBIENCE:-0}" == "1" ]]; then
    bash "$ROOT/compat/test_ambience_integration.sh"
else
    printf 'INFO: NppAmbience-Integrationstest übersprungen (NPPLX_TEST_AMBIENCE=1 aktiviert ihn).\n'
fi
