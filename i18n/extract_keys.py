#!/usr/bin/env python3
"""Extract NppLX UI source keys and maintain the canonical German pack."""

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "i18n" / "de.json"
STRING_RE = re.compile(r'"((?:\\.|[^"\\])*)"', re.S)


def decode(raw):
    return json.loads('"' + raw + '"')


def extract_keys():
    source = (ROOT / "main.cpp").read_text(encoding="utf-8")

    def literals_at(pos):
        values = []
        while True:
            while pos < len(source) and source[pos].isspace():
                pos += 1
            match = STRING_RE.match(source, pos)
            if not match:
                break
            values.append(decode(match.group(1)))
            pos = match.end()
        return "".join(values)

    keys = set()
    for match in re.finditer(r"I18n::t\(", source):
        pos = match.end()
        while pos < len(source) and source[pos].isspace():
            pos += 1
        if source.startswith("QStringLiteral", pos):
            pos += len("QStringLiteral")
            while pos < len(source) and source[pos].isspace():
                pos += 1
            if pos >= len(source) or source[pos] != "(":
                continue
            pos += 1
        elif pos >= len(source) or source[pos] != '"':
            continue
        value = literals_at(pos)
        if value:
            keys.add(value)

    manual = source.split("static const QVector<ManualEntry> entries = {", 1)[1]
    manual = manual.split("};", 1)[0]
    entry_re = re.compile(
        r'\{\s*"((?:\\.|[^"\\])*)"\s*,\s*'
        r'"((?:\\.|[^"\\])*)"\s*,\s*'
        r'"((?:\\.|[^"\\])*)"\s*,\s*'
        r'"((?:\\.|[^"\\])*)"\s*\}', re.S)
    for match in entry_re.finditer(manual):
        for index in (0, 1, 3):
            keys.add(decode(match.group(index + 1)))

    languages = (ROOT / "npplx_languages.h").read_text(encoding="utf-8")
    categories = languages.split(
        "inline const std::vector<const char *> &categories()", 1)[1]
    categories = categories.split("};", 1)[0]
    for match in STRING_RE.finditer(categories):
        keys.add(decode(match.group(1)))
    keys.update(("Hell", "Dunkel"))
    return sorted(keys)


def write_german(keys):
    pack = {
        "locale": "de",
        "nativeName": "Deutsch",
        "englishName": "German",
        "direction": "ltr",
        "strings": {key: key for key in keys},
    }
    PACK.write_text(json.dumps(pack, ensure_ascii=False, indent=2, sort_keys=True) + "\n",
                    encoding="utf-8")


def check_german(keys):
    try:
        pack = json.loads(PACK.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        print(f"de.json nicht lesbar: {error}", file=sys.stderr)
        return 1
    strings = pack.get("strings", {})
    expected = set(keys)
    actual = set(strings)
    missing = sorted(expected - actual)
    extra = sorted(actual - expected)
    changed = sorted(key for key in expected & actual if strings[key] != key)
    if missing or extra or changed:
        print(f"Fehlend: {missing}", file=sys.stderr)
        print(f"Zusaetzlich: {extra}", file=sys.stderr)
        print(f"Abweichende deutsche Werte: {changed}", file=sys.stderr)
        return 1
    print(f"OK: {len(keys)} deutsche Quelltexte vollständig")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--write-de", action="store_true",
                      help="de.json aus den aktuellen Quelltexten neu erzeugen")
    mode.add_argument("--check", action="store_true",
                      help="de.json gegen die aktuellen Quelltexte prüfen")
    args = parser.parse_args()
    keys = extract_keys()
    if args.write_de:
        write_german(keys)
        print(f"{PACK}: {len(keys)} Schlüssel geschrieben")
        return 0
    if args.check:
        return check_german(keys)
    json.dump(keys, sys.stdout, ensure_ascii=False, indent=2)
    sys.stdout.write("\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
