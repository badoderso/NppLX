# Notepad++-Plugins über Wine

Diese Kompatibilität startet das **offizielle portable Notepad++ für Windows x64**
in einem isolierten Wine-Prefix. Originale Plugin-DLLs laufen dabei im
Windows-Notepad++-Prozess unter Wine – **nicht** im Qt-Prozess von NppLX.

> **Sicherheit:** Wine ist keine Sandbox. Plugin-Code erhält Windows-
> Benutzerrechte (im Testfenster wurde „Administrator“ angezeigt) und kann über
> Wine-Laufwerkszuordnungen, typischerweise `Z:\`, auf dein Linux-Benutzerdateisystem
> zugreifen. Installiere und starte nur DLLs aus vertrauenswürdigen Quellen.

## Einrichten und starten

Voraussetzungen: Wine x64, Python 3, curl und unzip. Die Einrichtung benötigt
keine Root-Rechte und verändert weder `~/.wine` noch systemweite Wine-Pfade.

```bash
npplx-notepadpp setup       # offiziellen Portable-Download laden und Prefix initialisieren
npplx-notepadpp launch      # Notepad++ unter Wine starten
npplx-notepadpp version     # Launcher-, Portable- und Wine-Version anzeigen
```

Standardpfad: `~/.local/share/npplx/notepadpp-wine` mit `app/` und `prefix/`.
`NPPLX_WINE_ROOT` kann für isolierte Tests einen anderen absoluten Pfad setzen.
Der Installer lädt ausschließlich die festgelegte offizielle Version 8.9.9.1 und
prüft ihren SHA-256 gegen den fest im Skript gepinnten Referenzwert. Dieser Wert
wurde am 22.12.2026 mit dem offiziellen Release-Asset
[`npp.8.9.9.1.checksums.sha256`](https://github.com/notepad-plus-plus/notepad-plus-plus/releases/download/v8.9.9.1/npp.8.9.9.1.checksums.sha256)
abgeglichen; zur Laufzeit ist kein zusätzlicher Digest-Download
erforderlich.

## Einzelne 64-bit-DLL installieren

```bash
npplx-notepadpp install-plugin /absoluter/Pfad/Beispiel.dll
npplx-notepadpp plugins
npplx-notepadpp plugins-dir
npplx-notepadpp open-plugins
```

Das Ziel folgt der Notepad++-Konvention
`plugins/<Plugin-Name>/<Plugin-Name>.dll`. Der Launcher prüft MZ-/PE-Signatur,
AMD64/PE32+, DLL-Flag, Dateigröße und einen konservativen Dateinamen. Er lehnt
Symlinks, Pfad-Traversal und das Überschreiben einer abweichenden vorhandenen
DLL ab. Die Kopie wird erst nach Hash-Kontrolle atomar eingesetzt.

## Grenzen

- Unterstützt werden einzelne **64-bit-DLLs**. 32-bit-DLLs, Installer-EXEs und
  beliebige ZIP-Pakete werden nicht ausgeführt.
- Plugins mit zusätzlichen Abhängigkeiten oder begleitenden Dateien können
  weitere manuelle Installation nach der Notepad++-Dokumentation benötigen.
- Wine und das jeweilige Plugin können eigene Fehler verursachen. Logs liegen
  unter `launcher.log` und `setup.log` im Kompatibilitätsverzeichnis.
- Eine konkrete DLL ist erst nach Installation und einem echten Start unter
  Wine verifiziert. Der Name „Jan seins“ allein identifiziert kein Artefakt.
  Für 1.5.0 ist ausdrücklich die generische, mit MIME Tools, Converter und
  NppExport real geprüfte Integration der Release-Umfang; eine spezielle
  „Jan“-DLL wird nicht als getestet dargestellt und bleibt für einen späteren
  konkreten Test offen.

Quellen: [Notepad++ Plugins](https://npp-user-manual.org/docs/plugins/),
[Plugin Communication](https://npp-user-manual.org/docs/plugin-communication/),
[offizielle Releases](https://github.com/notepad-plus-plus/notepad-plus-plus/releases).
