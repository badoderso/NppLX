#!/usr/bin/env python3
"""Validate NppLX JSON language packs and optionally write a coverage report."""

import argparse
import collections
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
I18N = ROOT / "i18n"
LOCALE_RE = re.compile(r"^[a-z]{2,3}(?:-[a-z0-9]{1,8})*$")
PLACEHOLDER_RE = re.compile(r"%[1-4]")
MAX_PACK_BYTES = 1024 * 1024
MAX_NAME_BYTES = 128
MAX_KEY_BYTES = 512
MAX_VALUE_BYTES = 16384
MAX_STRINGS = 4096
MAX_TOTAL_PACK_BYTES = 8 * 1024 * 1024
MAX_PACK_FILES = 256
MAX_TOTAL_STRINGS = 16384


def utf8_size(text):
    return len(text.encode("utf-8"))


def load_pack(path):
    if path.stat().st_size > MAX_PACK_BYTES:
        raise ValueError("Datei überschreitet 1 MiB")
    data = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(data, dict):
        raise ValueError("JSON-Wurzel ist kein Objekt")
    for field in ("locale", "nativeName", "englishName", "direction", "strings"):
        if field not in data:
            raise ValueError(f"Feld fehlt: {field}")
    locale = data["locale"]
    if locale != path.stem or not LOCALE_RE.fullmatch(locale):
        raise ValueError(f"Ungültige Locale/Dateiname: {locale!r} / {path.stem!r}")
    if data["direction"] not in ("ltr", "rtl"):
        raise ValueError("direction muss ltr oder rtl sein")
    if locale in ("he", "yi") and data["direction"] != "rtl":
        raise ValueError("he/yi benötigen rtl")
    for field in ("nativeName", "englishName"):
        value = data[field]
        if not isinstance(value, str) or not value.strip() or utf8_size(value) > MAX_NAME_BYTES:
            raise ValueError(f"Ungültiger Name: {field}")
    strings = data["strings"]
    if not isinstance(strings, dict) or not strings or len(strings) > MAX_STRINGS:
        raise ValueError("strings muss ein nicht leeres Objekt mit höchstens 4096 Einträgen sein")
    return data


def validate():
    master_pack = json.loads((I18N / "de.json").read_text(encoding="utf-8"))
    master = master_pack["strings"]
    core = set((I18N / "core-keys.txt").read_text(encoding="utf-8").splitlines())
    errors = []
    if not core <= set(master):
        errors.append(f"Kernschlüssel fehlen im Master: {sorted(core - set(master))}")
    packs = []
    total_files = 0
    total_bytes = 0
    total_strings = 0
    for path in sorted(I18N.glob("*.json")):
        total_files += 1
        try:
            file_bytes = path.stat().st_size
            if file_bytes > 0:
                total_bytes += file_bytes
            data = load_pack(path)
            strings = data["strings"]
            total_strings += len(strings)
            extra = set(strings) - set(master)
            if extra:
                errors.append(f"{path.name}: Schlüssel außerhalb des Masters: {sorted(extra)}")
            for key, value in strings.items():
                if utf8_size(key) > MAX_KEY_BYTES:
                    errors.append(f"{path.name}: Schlüssel zu lang: {key!r}")
                if not isinstance(value, str) or not value or utf8_size(value) > MAX_VALUE_BYTES:
                    errors.append(f"{path.name}: ungültiger Wert für {key!r}")
                    continue
                if collections.Counter(PLACEHOLDER_RE.findall(key)) != collections.Counter(PLACEHOLDER_RE.findall(value)):
                    errors.append(f"{path.name}: Platzhalter.abweichung bei {key!r}")
                if key.count("\n") != value.count("\n"):
                    errors.append(f"{path.name}: Newline-Abweichung bei {key!r}")
                if (len(key) - len(key.lstrip())) != (len(value) - len(value.lstrip())) \
                        or (len(key) - len(key.rstrip())) != (len(value) - len(value.rstrip())):
                    errors.append(f"{path.name}: Rand-Whitespace-Abweichung bei {key!r}")
            locale = data["locale"]
            if locale in ("de", "en") and set(strings) != set(master):
                errors.append(f"{path.name}: Vollpaket hat nicht exakt den Master-Schlüsselbestand")
            if locale == "de":
                changed = [key for key, value in strings.items() if key != value]
                if changed:
                    errors.append(f"de.json: nicht identische Quelltexte: {changed}")
            packs.append({
                "locale": locale,
                "nativeName": data["nativeName"],
                "englishName": data["englishName"],
                "direction": data["direction"],
                "count": len(strings),
                "coreCount": len(set(strings) & core),
                "coverage": (100 * len(strings)) // len(master),
                "identical": sum(1 for key, value in strings.items() if key == value),
            })
        except (OSError, ValueError, json.JSONDecodeError) as error:
            errors.append(f"{path.name}: {error}")
    if total_files > MAX_PACK_FILES:
        errors.append(f"Aggregate: {total_files} Dateien überschreiten {MAX_PACK_FILES}")
    if total_bytes > MAX_TOTAL_PACK_BYTES:
        errors.append(f"Aggregate: {total_bytes} Bytes überschreiten {MAX_TOTAL_PACK_BYTES}")
    if total_strings > MAX_TOTAL_STRINGS:
        errors.append(f"Aggregate: {total_strings} Texte überschreiten {MAX_TOTAL_STRINGS}")
    return master, core, packs, errors, total_files, total_bytes, total_strings


def write_report(path, master, core, packs):
    lines = [
        "# NppLX-Sprachpakete",
        "",
        "## Installation und Auswahl",
        "",
        "1. NppLX beenden und die mitgelieferten JSON-Dateien mit `install.sh` installieren. "
        "Für eine benutzerlokale Installation ohne Root ist `PREFIX=\"$HOME/.local\" ./install.sh` "
        "vorgesehen, sofern die Build-Abhängigkeiten bereits installiert sind; fehlende "
        "Abhängigkeiten kann das Skript sonst über sudo systemweit nachinstallieren.",
        "2. Eigene Packs als UTF-8-JSON in den Ordner kopieren, der über "
        "`Sprache -> Sprachpaket-Ordner öffnen` angezeigt wird.",
        "3. NppLX neu starten und unter `Sprache` die gewünschte Sprache auswählen. "
        "Der Prozentsatz zeigt die tatsächliche Abdeckung des Master-Schlüsselbestands.",
        "",
        "Benutzerpakete haben Vorrang vor installierten Paketen gleicher Locale. "
        "`NPPLX_I18N_PATH` kann einen oder mehrere durch `:` getrennte isolierte "
        "Suchpfade setzen. Fehlende Texte fallen auf Englisch und danach auf den "
        "deutschen Quelltext zurück. Regionale Varianten wie `de-AT` nutzen `de`.",
        "",
        "Deutsch und Englisch sind vollständig. Die übrigen Pakete sind bewusst "
        "als Teilübersetzungen gekennzeichnet; keine Prozentaussage wird als "
        "Vollübersetzung ausgegeben. Weitere europäische Sprachen und Dialekte "
        "können als Drop-in-Pack mit zweibuchstabigem oder ISO-639-3-Code ergänzt werden.",
        "",
        "## Paketformat",
        "",
        "```json",
        "{",
        "  \"locale\": \"fr\",",
        "  \"nativeName\": \"Français\",",
        "  \"englishName\": \"French\",",
        "  \"direction\": \"ltr\",",
        "  \"strings\": {",
        "    \"Datei\": \"Fichier\"",
        "  }",
        "}",
        "```",
        "",
        "Deutsche Quelltexte sind die stabilen Schlüssel. `%1` bis `%4`, Newlines "
        "sowie führende und folgende Leerzeichen müssen erhalten bleiben. "
        "`direction` ist nur `ltr` oder `rtl`. Pro Datei gelten 1 MiB, höchstens "
        "4096 Texte, 512 Bytes pro Schlüssel und 16 KiB pro Wert. Über alle "
        "Suchpfade gelten zusätzlich 8 MiB, 256 Dateien und 16.384 Texte; beim "
        "Überschreiten überspringt der Loader die restlichen Pakete und meldet "
        "dies über Qt-Warnungen.",
        "",
        "## Coverage",
        "",
        f"Master: **{len(master)} Texte**; Kernliste: **{len(core)} Texte**; "
        f"Pakete: **{len(packs)}**.",
        "",
        "| Locale | Native name | English name | Dir | Texte | Core | Coverage |",
        "|---|---|---|---:|---:|---:|---:|",
    ]
    for pack in sorted(packs, key=lambda item: item["locale"]):
        lines.append(
            f"| {pack['locale']} | {pack['nativeName']} | {pack['englishName']} "
            f"| {pack['direction']} | {pack['count']} | {pack['coreCount']}/{len(core)} "
            f"| {pack['coverage']}% |")
    lines += [
        "",
        "## Prüfung und Qualitätsgrenze",
        "",
        "`python3 i18n/validate_packs.py` prüft Struktur, Loader-Grenzen, Schlüssel, "
        "Platzhalter, Newlines, Rand-Whitespace und Richtung. "
        "`python3 i18n/extract_keys.py --check` gleicht den Master mit dem Code ab. "
        "Die maschinelle Prüfung ersetzt keine muttersprachliche Review; unsichere "
        "Einzelübersetzungen können trotz validen Formats verbesserungswürdig sein.",
        "",
    ]
    path.write_text("\n".join(lines), encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, help="Markdown-Report schreiben")
    args = parser.parse_args()
    master, core, packs, errors, total_files, total_bytes, total_strings = validate()
    for error in errors:
        print(f"FEHLER: {error}", file=sys.stderr)
    if errors:
        print(f"{len(errors)} Fehler in {len(packs)} lesbaren Paketen", file=sys.stderr)
        return 1
    if args.report:
        write_report(args.report, master, core, packs)
    identical = sum(pack["identical"] for pack in packs if pack["locale"] not in ("de", "en"))
    print(f"OK: {len(packs)} Pakete, {len(master)} Master-Texte, {len(core)} Kerntexte")
    print(f"OK: Aggregate {total_files}/{MAX_PACK_FILES} Dateien, "
          f"{total_bytes}/{MAX_TOTAL_PACK_BYTES} Bytes, "
          f"{total_strings}/{MAX_TOTAL_STRINGS} Texte")
    print(f"Hinweis: {identical} mit dem Quelltext identische Werte in Teilpaketen; sprachlich prüfen.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
