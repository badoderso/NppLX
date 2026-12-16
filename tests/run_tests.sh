#!/usr/bin/env bash
# Baut und fuehrt den NppLX-Funktionstest headless aus.
set -euo pipefail
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(dirname "$DIR")"
OUT="$DIR/build"
mkdir -p "$OUT"

g++ -std=c++17 -fPIC -O1 -g \
    "$DIR/functional_test.cpp" \
    -I"$ROOT" \
    $(pkg-config --cflags Qt6Widgets Qt6PrintSupport Qt6Qscintilla 2>/dev/null \
      || pkg-config --cflags Qt6Widgets Qt6PrintSupport) \
    -I/usr/include/x86_64-linux-gnu/qt6/Qsci \
    $(pkg-config --libs Qt6Widgets Qt6PrintSupport Qt6Qscintilla 2>/dev/null \
      || pkg-config --libs Qt6Widgets Qt6PrintSupport) \
    -l:libqscintilla2_qt6.so.15 \
    -o "$OUT/functional_test"

QT_QPA_PLATFORM=offscreen "$OUT/functional_test"
