# NppLX-Sprachpakete

## Installation und Auswahl

1. NppLX beenden und die mitgelieferten JSON-Dateien mit `install.sh` installieren. Für eine benutzerlokale Installation ohne Root ist `PREFIX="$HOME/.local" ./install.sh` vorgesehen, sofern die Build-Abhängigkeiten bereits installiert sind; fehlende Abhängigkeiten kann das Skript sonst über sudo systemweit nachinstallieren.
2. Eigene Packs als UTF-8-JSON in den Ordner kopieren, der über `Sprache -> Sprachpaket-Ordner öffnen` angezeigt wird.
3. NppLX neu starten und unter `Sprache` die gewünschte Sprache auswählen. Der Prozentsatz zeigt die tatsächliche Abdeckung des Master-Schlüsselbestands.

Benutzerpakete haben Vorrang vor installierten Paketen gleicher Locale. `NPPLX_I18N_PATH` kann einen oder mehrere durch `:` getrennte isolierte Suchpfade setzen. Fehlende Texte fallen auf Englisch und danach auf den deutschen Quelltext zurück. Regionale Varianten wie `de-AT` nutzen `de`.

Deutsch und Englisch sind vollständig. Die übrigen Pakete sind bewusst als Teilübersetzungen gekennzeichnet; keine Prozentaussage wird als Vollübersetzung ausgegeben. Weitere europäische Sprachen und Dialekte können als Drop-in-Pack mit zweibuchstabigem oder ISO-639-3-Code ergänzt werden.

## Paketformat

```json
{
  "locale": "fr",
  "nativeName": "Français",
  "englishName": "French",
  "direction": "ltr",
  "strings": {
    "Datei": "Fichier"
  }
}
```

Deutsche Quelltexte sind die stabilen Schlüssel. `%1` bis `%4`, Newlines sowie führende und folgende Leerzeichen müssen erhalten bleiben. `direction` ist nur `ltr` oder `rtl`. Pro Datei gelten 1 MiB, höchstens 4096 Texte, 512 Bytes pro Schlüssel und 16 KiB pro Wert. Über alle Suchpfade gelten zusätzlich 8 MiB, 256 Dateien und 16.384 Texte; beim Überschreiten überspringt der Loader die restlichen Pakete und meldet dies über Qt-Warnungen.

## Coverage

Master: **303 Texte**; Kernliste: **28 Texte**; Pakete: **82**.

| Locale | Native name | English name | Dir | Texte | Core | Coverage |
|---|---|---|---:|---:|---:|---:|
| an | Aragonés | Aragonese | ltr | 26 | 23/28 | 8% |
| ast | Asturianu | Asturian | ltr | 28 | 23/28 | 9% |
| az | Azərbaycanca | Azerbaijani | ltr | 28 | 28/28 | 9% |
| ba | Башҡортса | Bashkir | ltr | 25 | 25/28 | 8% |
| be | Беларуская | Belarusian | ltr | 28 | 28/28 | 9% |
| bg | Български | Bulgarian | ltr | 28 | 28/28 | 9% |
| br | Brezhoneg | Breton | ltr | 27 | 27/28 | 8% |
| bs | Bosanski | Bosnian | ltr | 28 | 28/28 | 9% |
| ca | Català | Catalan | ltr | 28 | 28/28 | 9% |
| cnr | Crnogorski | Montenegrin | ltr | 28 | 23/28 | 9% |
| co | Corsu | Corsican | ltr | 27 | 23/28 | 8% |
| crh | Qırımtatarca | Crimean Tatar | ltr | 24 | 21/28 | 7% |
| cs | Čeština | Czech | ltr | 28 | 28/28 | 9% |
| csb | Kaszëbsczi | Kashubian | ltr | 25 | 21/28 | 8% |
| cv | Чӑвашла | Chuvash | ltr | 12 | 12/28 | 3% |
| cy | Cymraeg | Welsh | ltr | 28 | 28/28 | 9% |
| da | Dansk | Danish | ltr | 28 | 28/28 | 9% |
| de | Deutsch | German | ltr | 303 | 28/28 | 100% |
| dsb | Dolnoserbšćina | Lower Sorbian | ltr | 20 | 19/28 | 6% |
| el | Ελληνικά | Greek | ltr | 28 | 28/28 | 9% |
| en | English | English | ltr | 303 | 28/28 | 100% |
| es | Español | Spanish | ltr | 28 | 28/28 | 9% |
| et | Eesti | Estonian | ltr | 28 | 28/28 | 9% |
| eu | Euskara | Basque | ltr | 28 | 28/28 | 9% |
| ext | Estremeñu | Extremaduran | ltr | 23 | 20/28 | 7% |
| fi | Suomi | Finnish | ltr | 28 | 28/28 | 9% |
| fo | Føroyskt | Faroese | ltr | 27 | 27/28 | 8% |
| fr | Français | French | ltr | 28 | 28/28 | 9% |
| fy | Frysk | Western Frisian | ltr | 27 | 27/28 | 8% |
| ga | Gaeilge | Irish | ltr | 28 | 28/28 | 9% |
| gag | Gagauz dili | Gagauz | ltr | 26 | 22/28 | 8% |
| gd | Gàidhlig | Scottish Gaelic | ltr | 28 | 28/28 | 9% |
| gl | Galego | Galician | ltr | 28 | 28/28 | 9% |
| gv | Gaelg | Manx | ltr | 12 | 12/28 | 3% |
| he | עברית | Hebrew | rtl | 28 | 28/28 | 9% |
| hr | Hrvatski | Croatian | ltr | 28 | 28/28 | 9% |
| hsb | Hornjoserbšćina | Upper Sorbian | ltr | 19 | 18/28 | 6% |
| hu | Magyar | Hungarian | ltr | 28 | 28/28 | 9% |
| hy | Հայերեն | Armenian | ltr | 28 | 28/28 | 9% |
| is | Íslenska | Icelandic | ltr | 28 | 28/28 | 9% |
| it | Italiano | Italian | ltr | 28 | 28/28 | 9% |
| ka | ქართული | Georgian | ltr | 28 | 28/28 | 9% |
| kl | Kalaallisut | Greenlandic | ltr | 15 | 15/28 | 4% |
| krl | Karjalan kieli | Karelian | ltr | 23 | 23/28 | 7% |
| kw | Kernowek | Cornish | ltr | 11 | 11/28 | 3% |
| lb | Lëtzebuergesch | Luxembourgish | ltr | 24 | 24/28 | 7% |
| lij | Lìgure | Ligurian | ltr | 21 | 18/28 | 6% |
| lmo | Lumbard | Lombard | ltr | 20 | 18/28 | 6% |
| lt | Lietuvių | Lithuanian | ltr | 28 | 28/28 | 9% |
| lv | Latviešu | Latvian | ltr | 28 | 28/28 | 9% |
| mk | Македонски | Macedonian | ltr | 28 | 28/28 | 9% |
| mt | Malti | Maltese | ltr | 26 | 26/28 | 8% |
| mwl | Mirandés | Mirandese | ltr | 25 | 22/28 | 8% |
| nap | Napulitano | Neapolitan | ltr | 21 | 18/28 | 6% |
| nb | Norsk bokmål | Norwegian Bokmål | ltr | 28 | 28/28 | 9% |
| nds | Plattdüütsch | Low German | ltr | 26 | 26/28 | 8% |
| nl | Nederlands | Dutch | ltr | 28 | 28/28 | 9% |
| nn | Norsk nynorsk | Norwegian Nynorsk | ltr | 28 | 28/28 | 9% |
| pl | Polski | Polish | ltr | 28 | 28/28 | 9% |
| pt | Português | Portuguese | ltr | 28 | 28/28 | 9% |
| rm | Rumantsch | Romansh | ltr | 21 | 21/28 | 6% |
| ro | Română | Romanian | ltr | 28 | 28/28 | 9% |
| rom | Romani čhib | Romani | ltr | 9 | 9/28 | 2% |
| ru | Русский | Russian | ltr | 28 | 28/28 | 9% |
| rue | Русиньскый | Rusyn | ltr | 25 | 22/28 | 8% |
| sc | Sardu | Sardinian | ltr | 18 | 16/28 | 5% |
| scn | Sicilianu | Sicilian | ltr | 26 | 22/28 | 8% |
| se | Davvisámegiella | Northern Sami | ltr | 18 | 18/28 | 5% |
| sk | Slovenčina | Slovak | ltr | 28 | 28/28 | 9% |
| sl | Slovenščina | Slovenian | ltr | 28 | 28/28 | 9% |
| sq | Shqip | Albanian | ltr | 28 | 28/28 | 9% |
| sr | Српски | Serbian | ltr | 28 | 28/28 | 9% |
| stq | Seeltersk | Saterland Frisian | ltr | 14 | 14/28 | 4% |
| sv | Svenska | Swedish | ltr | 28 | 28/28 | 9% |
| szl | Ślōnsko godka | Silesian | ltr | 27 | 23/28 | 8% |
| tr | Türkçe | Turkish | ltr | 28 | 28/28 | 9% |
| tt | Татарча | Tatar | ltr | 25 | 25/28 | 8% |
| uk | Українська | Ukrainian | ltr | 28 | 28/28 | 9% |
| vec | Vèneto | Venetian | ltr | 24 | 21/28 | 7% |
| vep | Vepsän kel’ | Veps | ltr | 14 | 14/28 | 4% |
| xal | Хальмг келн | Kalmyk | ltr | 14 | 12/28 | 4% |
| yi | ייִדיש | Yiddish | rtl | 21 | 21/28 | 6% |

## Prüfung und Qualitätsgrenze

`python3 i18n/validate_packs.py` prüft Struktur, Loader-Grenzen, Schlüssel, Platzhalter, Newlines, Rand-Whitespace und Richtung. `python3 i18n/extract_keys.py --check` gleicht den Master mit dem Code ab. Die maschinelle Prüfung ersetzt keine muttersprachliche Review; unsichere Einzelübersetzungen können trotz validen Formats verbesserungswürdig sein.
