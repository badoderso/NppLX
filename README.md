# NppLX

A tabbed text editor in the style of Notepad++ for Linux.
Written in C++17 with Qt6 Widgets and QScintilla (the Scintilla editing component).
Current source version: **1.6.0** (`version.h`).

> NppLX is an independent reimplementation of the editor's behavior. It is not part of
> Notepad++ and is not endorsed by its maintainers. Notepad++ is a trademark of its
> respective owners; NppLX is not affiliated with them.

## Architecture

Following the original, NppLX consists of two building blocks:

- Editing component: Scintilla, bound through QScintilla (the same engine the original uses)
- UI framework: Qt Widgets (replacing the original's Win32 framework)

## Screenshot

![NppLX with an open Markdown file in the dark theme](assets/screenshot.png)

![NppLX with an open Markdown file in the light theme](assets/screenshot-light.png)

## Features

- Tabbed multi-document interface with movable tabs, modification indicators
  and session restore (open files, window geometry)
- Recently opened files
- Find/replace: case sensitivity, whole-word, PCRE2 regular expressions with
  match/depth limits and cooperative time-budget checks between match calls,
  forward and backward search with a text/pattern/range-invalidated match cache,
  "replace all" as a single undo action, correct empty-match handling, live "highlight all
  matches", match counter, "replace in selection" and persisted search options
- One shared regex engine for single search, count/highlight, find all and
  find in files; Unicode positions are mapped between UTF-16, code points and
  Scintilla UTF-8 bytes, including non-BMP characters
- Find all: result list in a dock, click to jump to the exact document, line,
  code-point column and match selection
- Find in files (Ctrl+Shift+F): recursive folder search with file name filter
  and optional regex; hidden files are included, binary and oversized files
  are skipped, and 8 ms chunks keep the UI responsive with live counters,
  result limits, regex error reporting and cancellation
- Command palette (Ctrl+K): search and run visible menu actions; arrow keys
  work directly from the filter field, Enter executes and Escape cancels
- 129 registered languages, 127 with syntax lexers (Python, C, C++, C#, Java,
  JavaScript, TypeScript, Go, Rust, HTML, CSS, SQL, Markdown, YAML, JSON, Bash,
  ...); CSV and log files intentionally remain plain text. The central registry
  (`npplx_languages.h`) drives a language menu grouped by category
- Optional code execution (Ausfuehren menu, F5): off by default (opt-in via
  "Code-Ausfuehrung erlauben"). Every run uses a fresh temporary buffer copy,
  never the source file or source directory. Local runs and optional
  **experimental** Docker runs have process-group stop and a 60-second timeout. The group is checked
  independently of the direct parent, so a child ignoring SIGTERM is still
  stopped. Docker mode never silently falls back to local execution, pulls no
  images implicitly, mounts only the temporary directory and applies network,
  memory, CPU, PID and privilege restrictions
- Line numbers, code folding, bracket matching, auto-completion
- Live Markdown preview (F9): renders headings, lists, tables, code blocks,
  quotes, links and emphasis while you type
- PDF export: File -> "Export as PDF ..." or from the header bar of the
  Markdown view; Markdown is rendered, other files are exported as plain text;
  print output supported as well (Ctrl+P). Symbolic-link output targets are
  rejected centrally and identical input/output paths are detected
- Headless command-line converter (no GUI required, works on servers):

```
npplx --to-pdf input.md                   # writes input.pdf next to it
npplx --to-pdf input.md output.pdf
npplx --to-pdf notes.txt letter.pdf --plain
npplx --version
npplx --help
```

- Line operations: duplicate line (Ctrl+D), delete line (Ctrl+L),
  move line (Ctrl+Shift+Arrow), stable sorting, order-preserving duplicate
  removal, whitespace trimming, remove empty/blank lines, line numbering and
  join lines (Ctrl+J)
- Case conversion: upper (Ctrl+Shift+U), lower (Ctrl+U), title case, sentence
  case and inverted case
- Line comments (Ctrl+Q or Ctrl+/) and matched block comments
  (Ctrl+Shift+Q or Ctrl+Shift+/), including selections and languages without
  a valid block pair
- Bookmarks in the margin: toggle (Ctrl+F2), jump (F2 / Shift+F2), clear all
- Document statistics (lines, words, characters, selection)
- Dominant line-ending detection and conversion (Unix/Windows/classic Mac);
  reselecting the active mode does not mark the document as modified
- UTF-8, UTF-8 BOM, UTF-16 LE/BE and UTF-32 LE/BE with BOM, plus ANSI
  (Latin-1). Common BOM-less UTF-16/32 byte patterns use a conservative
  NUL-distribution heuristic with a visible warning; detected no-BOM files
  are written back without adding a BOM. Includes byte-preserving round
  trips, Unicode validation and a 64 MiB input limit
- 9 themes (Hell, Dunkel, Monokai, Dracula, Nord, Solarized Hell/Dunkel,
  Gruvbox Hell/Dunkel) with matching app-wide styling, zoom and status bar
- Native, reduced-motion chrome with consistent R4/R8/R12/R16 radii, one
  custom title bar per dock, 44 px interaction targets with slim 2 px splitter
  lines, visible selection and search markers, and independently calculated
  contrast checks for every theme
- Fullscreen (F11) and always-on-top (F12)
- Extras: read-only toggle (Ctrl+Shift+R), open containing folder, copy file
  path, close other tabs, indent/outdent selection (Tab / Shift+Tab)

## Languages and F1 manual

NppLX ships **82 JSON language packs**:

- German and English cover all **303** registered UI and manual texts.
- 80 additional European and other locale packs contain genuine partial
  translations. The searchable `Sprache` dialog shows every pack with its
  exact coverage percentage and supports arrow keys, Enter, Escape and
  Home/End in the filter; missing texts fall back to English and then to the
  German source text.
  Partial packs are never
  presented as complete translations.

See [`i18n/LANGPACKS.md`](i18n/LANGPACKS.md) for the complete locale/coverage
table, the JSON format and translator instructions.

To install a custom pack, copy its UTF-8 JSON file into the folder opened by
`Sprache -> Sprachpaket-Ordner öffnen`, restart NppLX and select the language.
User packs override installed packs with the same locale. `NPPLX_I18N_PATH`
can specify one or more colon-separated isolated pack directories. Regional
variants such as `de-AT` fall back to `de`.

**F1** opens the searchable manual. It contains curated workflows, native
editor shortcuts and entries generated from all menu actions. Ctrl+F focuses
the filter, arrow keys navigate directly from the filter, and Esc closes the
manual.

Important shortcuts include:

| Action | Shortcut |
|---|---|
| Manual / command palette | F1 / Ctrl+K |
| New / open / save | Ctrl+N / Ctrl+O / Ctrl+S |
| Save As / Save All | Ctrl+Alt+S / Ctrl+Shift+S |
| Close tab / all tabs / exit | Ctrl+W / Ctrl+Shift+W / Alt+F4 |
| Next / previous tab | Ctrl+Tab / Ctrl+Shift+Tab or Ctrl+PageDown / Ctrl+PageUp |
| Find / replace / find in files | Ctrl+F / Ctrl+H / Ctrl+Shift+F |
| Next / previous match | F3 / Shift+F3 |
| Line comment / block comment | Ctrl+Q or Ctrl+/ / Ctrl+Shift+Q or Ctrl+Shift+/ |
| Run / stop / Markdown / fullscreen | F5 / Shift+F5 / F9 / F11 |

## Original Notepad++ plugins via Wine

NppLX optionally installs and starts the official portable Notepad++ for
Windows x64 in an isolated Wine prefix. Original 64-bit plugin DLLs run in
that **separate Windows process**, not inside the Qt process. The menu
`Notepad++ (Wine)` provides generic setup/launch, single-DLL installation,
access to the plugin folder, and dedicated actions for **NppAmbience by
Konsales**:

```bash
npplx-notepadpp setup
npplx-notepadpp setup-ambience
npplx-notepadpp launch
npplx-notepadpp install-plugin /absolute/path/Example.dll
npplx-notepadpp version
```

The generic setup downloads only the pinned Notepad++ 8.9.9.1 x64 portable
release and verifies its SHA-256 digest. `setup-ambience` additionally installs
the pinned **NppAmbience 1.0.0** release by **Konsales** (GPL-3.0-or-later) and
its hash-verified, user-local **Wine Staging 11.23** runtime. The real overlay,
menu and effect toggle were tested with that combination; Stock Wine 10 could
load the menu but not create the DirectComposition device. See
[`compat/README.md`](compat/README.md) for sources, hashes, prefix locations,
DLL checks, logs and limitations. **Wine is not a sandbox**: plugins receive
the Windows user's privileges and can typically access Linux user files through
`Z:`. Install only DLLs from trusted sources. Other plugins and future versions
require their own real launch verification.

## Requirements

Qt >= 6.5 (Widgets, PrintSupport) and QScintilla >= 2.13 (Qt6 variant);
the QScintilla minimum is also enforced by a compile-time version guard.
Linux with X11 or Wayland; the command-line converter also works fully headless.
The installer requires Python 3. The optional generic Wine compatibility
additionally requires Wine x64, curl and unzip. The dedicated NppAmbience setup
uses curl, dpkg-deb and its pinned user-local Wine Staging runtime on Ubuntu
26.04 amd64; an existing compatible runtime can be supplied with
`NPPLX_WINE_RUNTIME_ROOT`.

## Installation

### From a release (.deb, Debian/Ubuntu, amd64)

Download an available `npplx_X.Y.Z-1_amd64.deb` from the
[releases page](https://github.com/badoderso/NppLX/releases) and install it,
replacing `X.Y.Z` with the downloaded version:

```
sudo apt install ./npplx_X.Y.Z-1_amd64.deb
```

Check the releases page for the newest package actually published there; a
source push does not automatically create a release asset. Removal of a
package installation: `sudo apt remove npplx`.

### Build a simple .deb yourself (Ubuntu 26.04 amd64)

```bash
packaging/build-deb.sh
sudo apt install ./dist/npplx_1.6.0-1_amd64.deb
# Later, without touching your documents or ~/.config/NppLX:
sudo apt remove npplx
```

The rootless build derives runtime dependencies with `dpkg-shlibdeps` and
creates the SHA-256 file beside the package. Wine remains optional and is not
a hard dependency. To verify installation and removal in a disposable DPKG
root without changing the host:

```bash
packaging/test-deb.sh dist/npplx_1.6.0-1_amd64.deb
```

### From source (install.sh)

The bundled script installs missing dependencies (detected package manager:
Debian/Ubuntu, Arch, Fedora, openSUSE), builds NppLX in `build/` and
installs the binary, menu entry, icon, language packs and optional Wine
launcher:

```
gh repo clone badoderso/NppLX   # or: git clone https://github.com/badoderso/NppLX.git
cd NppLX
./install.sh
```

Install into the user directory (prefix with `PREFIX`):

```
PREFIX="$HOME/.local" ./install.sh
```

This is rootless when the build dependencies are already installed. If they
are missing, `install.sh` can use `sudo` and the detected system package
manager; prepare the dependencies first when no root or system package change
is allowed.

Language packs are installed as `${PREFIX}/share/npplx/i18n/*.json` together
with `LANGPACKS.md`. The Wine launcher is installed as
`${PREFIX}/bin/npplx-notepadpp`.

Every installation records SHA-256 hashes in
`${PREFIX}/share/npplx/install-manifest.sha256`. The installer refuses
symlinks, foreign pre-manifest files and modified owned files instead of
overwriting them. After manually verifying that an old installation really
belongs to NppLX, `PREFIX="$HOME/.local" ./install.sh --migrate-legacy`
adopts it into the manifest and updates it.

Uninstall (uninstall.sh):

```
./uninstall.sh            # removes manifest-owned, unmodified files from common prefixes
NPPLX_PREFIXES="$HOME/.local" ./uninstall.sh
                           # limits removal to an explicit prefix list
```

`install.sh --uninstall` supports the same `PREFIX`. Removal uses the manifest,
not the current binary or I18n source files, and preserves foreign files,
custom language packs, symlinks and locally modified files. The uninstall
entry point still requires the project's `install.sh`/`uninstall.sh` scripts.
`--purge` additionally deletes the verified project working tree only below
`$HOME` and requires the explicit confirmation `NPPLX_PURGE_CONFIRM=DELETE`.

The installed binary, desktop files, language packs and manifests do not depend
on the source directory for normal use. The source directory and its scripts
are needed for maintenance, updates and manifest-based removal.

### Manual build

```
# Debian/Ubuntu
sudo apt install build-essential cmake pkg-config python3 qt6-base-dev libqscintilla2-qt6-dev

# Arch/Manjaro
sudo pacman -S base-devel cmake qt6-base qscintilla-qt6

# Fedora
sudo dnf install gcc-c++ make cmake qt6-qtbase-devel qscintilla-qt6-devel
```

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/npplx [file1 file2 ...]
```

Without CMake, direct compilation (Debian/Ubuntu; the pkg-config name of
QScintilla is distribution-specific, hence the explicit library here):

```
g++ -std=c++17 -O2 -fPIC -o npplx main.cpp i18n.cpp \
    $(pkg-config --cflags --libs Qt6Widgets Qt6PrintSupport) \
    -lqscintilla2_qt6
```

For a manual installation, copy `i18n/*.json` and `i18n/LANGPACKS.md` to
`~/.local/share/npplx/i18n` or the directory shown by the language menu.

## Command-line PDF converter

```
npplx --to-pdf <input-file> [output-file] [--plain]
```

- Files ending in .md, .markdown, .mdown or .mkd are rendered as Markdown;
  everything else is treated as plain text. --plain forces plain-text output
  for Markdown files as well.
- If no output file is given, the PDF is written next to the input file.
- UTF-8/UTF-8 BOM, UTF-16 LE/BE BOM and UTF-32 LE/BE BOM are detected;
  common BOM-less UTF-16/32 patterns are detected heuristically. Invalid input
  falls back to byte-preserving Latin-1. Input is limited to 64 MiB and is
  never modified by the converter.
- Canonically identical input/output is rejected. A symbolic-link output is
  rejected before writing, protecting its target. An atomic hardlink output
  replaces only the directory entry and leaves the input inode unchanged.
- Exit codes: 0 on success, 2 for usage errors, unknown options, excess
  arguments, identical input/output or symlink output, 1 on read, size or
  write errors. Unknown options never open the GUI implicitly.

## Testing

`tests/run_tests.sh` builds the test binaries and the real application, then
runs every suite with a hard timeout. The current strict evidence run executes
**1,584 checks with zero failures**:

- 342 functional checks covering the original feature groups and GUI/tab
  management in offscreen mode
- 482 regression, security and performance checks covering Unicode, empty
  regex matches, selection boundaries, atomic save failures, BOM/no-BOM
  UTF-16/UTF-32 round trips, Markdown links/CSS, responsive file search, runner process
  trees, timeouts and large documents
- 97 focused checks for language-pack loading/fallback/invalid packs, PCRE2
  limits, non-BMP positions, empty replacements, block comments, shortcut
  conflicts, modal keyboard navigation, EOL state, BOM errors, PDF symlinks
  and a real SIGTERM-ignoring child process
- 464 UI/design checks for contrast (including selection and search-indicator
  blends), 44 px targets, slim 2 px splitter lines, toolbar/dock metrics,
  themes, Markdown rendering, searchable language selection, modal keyboard
  navigation, settings isolation
  and pixel-verified light/dark rendering
- 52 search-regression checks (including cache order/invalidation and a
  4,000-match/100-step lag probe) and 21 isolated I18n-loader checks
- 77 process-level CLI checks, including UTF-32 and no-BOM input; produced
  PDFs are validated with `qpdf --check` and content checked with `pdftotext`
- 39 isolated installation checks in temporary prefixes, including manifest
  updates, migration, uninstall, symlink attacks and preservation of foreign
  files; system package installation is never started by the test
- 10 Python compatibility-launcher unit tests, including managed Wine selection and distribution symlink resolution

`tests/run_tests.sh` also runs `i18n/extract_keys.py --check` and
`i18n/validate_packs.py`: the 303 master texts are compared with the code and
all 82 packs are checked against per-file and aggregate loader limits.
GUI, CLI and installation tests use temporary XDG config/data/cache directories;
the C++ suites also isolate Qt's `NativeFormat` explicitly. The UI suite checks
the resulting settings path and verifies light/dark screenshots by pixel values,
so the developer's real configuration is not used as test input or output.
The optional real integration tests are separate and are **not** included in
the 1,584 total. `NPPLX_TEST_WINE=1` checks portable Notepad++ with MIME Tools,
Converter and NppExport. `NPPLX_TEST_AMBIENCE=1` additionally checks the pinned
NppAmbience release with managed Wine Staging, its menu, GPU/overlay log and a
pixel-verified effect toggle. Both require network access and their documented
external runtime; arbitrary third-party DLLs and future plugin versions are not
covered by those results.

Reproduce the strict test build with:

```bash
CXXFLAGS="-Wall -Wextra -Wpedantic -Werror" NPPLX_TEST_TIMEOUT=300 bash tests/run_tests.sh
```

The log records compiler and sanitizer flags, test-binary SHA-256 hashes and,
for sanitizer runs, the verified ASan/UBSan runtime linkage. Shellcheck,
`bash -n` and `git diff --check` are executed by the runner itself.

A strict CMake Release build uses C++17 with extensions off and completes with
`-Wall -Wextra -Wpedantic -Werror`. The same 1,584 checks also pass with
AddressSanitizer, UndefinedBehaviorSanitizer and leak detection, with no
sanitizer findings. Shellcheck and `bash -n` pass for the installation,
compatibility and test scripts, and `git diff --check` is clean.

These checks are broad evidence, not a guarantee for every possible input or
a promise that every device will never lag. Known limits remain:

- Code execution is opt-in. A malicious native child can escape its process
  group with `setsid`; NppLX does not claim a cgroup sandbox. A theoretical
  process-group-ID reuse race remains during polling. Docker cleanup still
  uses detached process startup, and a real Docker run was not available
  in the evidence environment; the UI therefore labels this mode
  **experimentell/experimental**. Missing-Docker behavior and the prohibition
  of a silent local fallback are tested.
- Mid-surrogate match boundaries remain an edge case. BOM-less detection is
  heuristic and cannot identify every Unicode byte pattern; NUL-containing or
  heuristically detected files therefore produce a visible warning. Regex
  navigation caches only complete result sets; huge/limited searches use a
  bounded direct fallback with linear work. The regex time budget is
  cooperative and checked between match calls, not inside one already running
  PCRE2 match.
- Live search above 1 MiB is skipped before copying the document to keep typing
  responsive; explicit **Zählen** remains available with the documented regex
  time/result budgets. Indicator painting has a separate 256 KiB limit.
- Physical printing and native-speaker review of every translation were not
  performed. The pack validator explicitly reports identical source values in
  partial packs for linguistic review.
- Wine is not a sandbox, and each third-party plugin requires its own trust
  review and real launch test. Wine Staging can retain NppAmbience's last frame
  after disabling effects until the editor repaints (type or scroll).

## Third-party components

- [Qt 6](https://www.qt.io) - LGPL-3.0/GPL-3.0 (GPL-3 applies here)
- [QScintilla](https://riverbankcomputing.com/software/qscintilla) -
  Qt binding of the [Scintilla](https://www.scintilla.org) editing component,
  GPL-2.0/GPL-3.0 (GPL-3 applies here)
- [Notepad++](https://notepad-plus-plus.org) - behavior reference; the optional
  Wine setup downloads and hash-verifies the official portable Windows binary.
  No Notepad++ source code is included in this repository
- [NppAmbience](https://github.com/Konsales/NppAmbience) by **Konsales** -
  GPL-3.0-or-later atmospheric Notepad++ overlay; the dedicated setup downloads
  the pinned original release and verifies its real Wine Staging render path
- [Wine](https://www.winehq.org) and Wine Staging - optional external
  compatibility layers for original Windows plugin DLLs; not bundled in Git

## Contributing

Bug reports and pull requests are welcome. Please keep the product code in
C++17 with Qt6 and QScintilla, document optional Python/Wine compatibility
separately, and make sure the project builds cleanly before submitting.

After changing visible source texts, run:

```
python3 i18n/extract_keys.py --write-de
# Update the affected JSON translations, then run all checks and validators:
CXXFLAGS="-Wall -Wextra -Wpedantic -Werror" NPPLX_TEST_TIMEOUT=300 bash tests/run_tests.sh
```

Update the affected JSON translations as well; do not mark a partial pack as
complete merely to increase its percentage.

## License

GPL-3.0-or-later, see [LICENSE](LICENSE). NppLX is licensed under the GPL-3.0
because QScintilla is bound to the GPL; the Scintilla editing component must be
named as required by its license.
