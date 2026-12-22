# Notepad++-Plugins über Wine

Diese Kompatibilität startet das **offizielle portable Notepad++ für Windows x64**
in einem isolierten Wine-Prefix. Originale Plugin-DLLs laufen dabei im
Windows-Notepad++-Prozess unter Wine – **nicht** im Qt-Prozess von NppLX.

> **Sicherheit:** Wine und Wine Staging sind keine Sandbox. Plugin-Code erhält
> Windows-Benutzerrechte (im Testfenster wurde „Administrator“ angezeigt) und
> kann über Wine-Laufwerkszuordnungen, typischerweise `Z:\`, auf dein
> Linux-Benutzerdateisystem zugreifen. Installiere und starte nur DLLs aus
> vertrauenswürdigen Quellen.

## Einrichten und starten

Voraussetzungen für die generische Integration: Wine x64, Python 3, curl und
unzip. Die Einrichtung benötigt keine Root-Rechte und verändert weder `~/.wine`
noch systemweite Wine-Pfade.

```bash
npplx-notepadpp setup       # offiziellen Portable-Download laden und Prefix initialisieren
npplx-notepadpp launch      # Notepad++ unter Wine starten
npplx-notepadpp version     # Launcher-, Portable-, Plugin- und Wine-Version anzeigen
```

Standardpfad: `~/.local/share/npplx/notepadpp-wine` mit `app/` und `prefix/`.
`NPPLX_WINE_ROOT` kann für isolierte Tests einen anderen absoluten Pfad setzen.
Der Installer lädt ausschließlich die festgelegte offizielle Version 8.9.9.1 und
prüft ihren SHA-256 gegen den fest im Skript gepinnten Referenzwert.

## NppAmbience von Konsales

NppLX unterstützt ausdrücklich **[NppAmbience](https://github.com/Konsales/NppAmbience)**
von **Konsales**, ein atmosphärisches Overlay-Plugin mit Licht, Schatten, Schnee,
Pflanzen und weiteren Welten. NppAmbience steht unter **GPL-3.0-or-later**;
Copyright (C) 2026 Konsales. NppLX bündelt die DLL nicht im Git-Repository.

```bash
npplx-notepadpp setup-ambience  # gepinntes Plugin + kompatible Wine-Laufzeit einrichten
npplx-notepadpp launch          # Notepad++ mit NppAmbience starten
```

Das Setup lädt das originale **NppAmbience 1.0.0 x64**-Release und prüft ZIP-
und DLL-Hash. Für das Direct3D-11-/DirectComposition-Overlay richtet es außerdem
**Wine Staging 11.23** ausschließlich lokal unter
`~/.local/share/npplx/wine-staging-11.23` ein; das System-Wine bleibt unverändert.
Das Wine-Paket ist für **Ubuntu 26.04 (resolute), amd64**, gepinnt und hash-geprüft.
`NPPLX_WINE_RUNTIME_ROOT` kann einen vorhandenen kompatiblen Runtime-Pfad
angeben; `NPPLX_WINE_BIN` überschreibt die Wine-Binary ausdrücklich.
`NPPLX_WINE_LAUNCHER` kann bei einer abweichenden Installation den Pfad zum
Python-Launcher angeben.

Unter Stock-Wine 10 wurde das Plugin zwar geladen und im Menü angezeigt, aber
`DCompositionCreateDevice` scheiterte mit `0x80004001`. Mit der verwalteten
Wine-Staging-Laufzeit wurden `GpuDevice ready`, `Overlay attached`, das
NppAmbience-Menü und das sichtbare Umschalten des Overlays real getestet.
Das ist ein Nachweis für die gepinnte Plugin-/Wine-Kombination, keine Garantie
für jede GPU, jedes Wine-Build oder jede künftige Plugin-Version.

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
  beliebige ZIP-Pakete werden nicht ausgeführt. Das dedizierte NppAmbience-Setup
  ist die Ausnahme und akzeptiert nur das oben gepinnte Original-Release.
- Plugins mit zusätzlichen Abhängigkeiten oder begleitenden Dateien können
  weitere manuelle Installation nach der Notepad++-Dokumentation benötigen.
- Wine, Wine Staging und das jeweilige Plugin können eigene Fehler verursachen.
  Nach dem Ausschalten der NppAmbience-Effekte kann Wine das letzte Frame bis
  zur nächsten Editor-Aktualisierung stehen lassen; Tippen oder Scrollen entfernt
  es. Der Integrationstest löst diesen Repaint ausdrücklich aus.
  Logs liegen unter `launcher.log`, `setup.log`, `ambience-setup.log` und
  `plugins/Config/NppAmbience.log` im jeweiligen Kompatibilitätsverzeichnis.
- Eine konkrete DLL ist erst nach Installation und einem echten Start verifiziert.
  Für NppAmbience 1.0.0 mit Wine Staging 11.23 liegt dieser Nachweis vor; für
  beliebige andere DLLs oder künftige Versionen gilt er nicht automatisch.

Quellen: [NppAmbience von Konsales](https://github.com/Konsales/NppAmbience),
[Notepad++ Plugins](https://npp-user-manual.org/docs/plugins/),
[Plugin Communication](https://npp-user-manual.org/docs/plugin-communication/),
[offizielle Notepad++-Releases](https://github.com/notepad-plus-plus/notepad-plus-plus/releases),
[WineHQ](https://www.winehq.org/).
