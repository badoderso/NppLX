// NppLX - central language registry
// Data-driven table of 129 programming / markup / config
// languages: display name, QScintilla lexer, file extensions, line-comment
// token, menu category and an optional "run" specification.
// License: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QStringList>
#include <QFileInfo>

#include <unordered_map>
#include <vector>

namespace npplx {

// Lexer kinds backed by the QScintilla lexers shipped with Qt6 QScintilla.
enum class Lex {
    None, CPP, Python, Java, CSharp, JavaScript, HTML, XML, CSS, Bash, SQL,
    Properties, Makefile, Lua, Ruby, Pascal, Diff, JSON, YAML, Markdown,
    CMake, Batch, Perl, TCL, D, Fortran, Fortran77, Matlab, Octave,
    PostScript, POV, Spice, TeX, Verilog, VHDL, Asm, NASM, MASM,
    Hex, IntelHex, TekHex, SRec, CoffeeScript, IDL, AVS
};

// How a language is executed when "Run" is used.
enum class RunMode {
    None,    // not runnable
    Direct,  // <runCmd> <file>            (python3 x.py, node x.js, ...)
    Shell,   // run through /bin/sh -c     (shell scripts)
    C,       // gcc <file> -o tmp && run
    Cpp,     // g++ <file> -o tmp && run
    Java     // javac <file> && java -cp <dir> <Class>
};

struct LangDef {
    const char *name;      // display name (also the key in the language menu)
    Lex lexer;             // QScintilla lexer to use (Lex::None = plain text)
    const char *exts;      // comma-separated lower-case extensions (no dot)
    const char *comment;   // line-comment token ("" = none)
    const char *category;  // submenu in the language menu
    RunMode run;           // how to execute
    const char *runCmd;    // interpreter / compiler command for local mode
    const char *image;     // docker image used in container mode
};

// Categories used for the submenus of "Ansicht -> Sprache".
inline const std::vector<const char *> &categories()
{
    static const std::vector<const char *> c = {
        "Skriptsprachen", "Web & Markup", "System & Low-Level",
        "Daten & Konfiguration", "Build & DevOps", "Wissenschaftlich",
        "Sonstige"
    };
    return c;
}

// The registry. Keep sorted roughly by popularity inside each category.
inline const std::vector<LangDef> &languages()
{
    static const std::vector<LangDef> L = {
        // ------------------------------------------------ Skriptsprachen
        {"Python",       Lex::Python,   "py,pyw,pyi",            "#",  "Skriptsprachen", RunMode::Direct, "python3", "python:3-slim"},
        {"JavaScript",   Lex::JavaScript,"js,mjs,cjs,jsx",       "//", "Skriptsprachen", RunMode::Direct, "node",    "node:slim"},
        {"TypeScript",   Lex::JavaScript,"ts,tsx,mts,cts",       "//", "Skriptsprachen", RunMode::Direct, "npx --no-install tsx", "node:slim"},
        {"Bash",         Lex::Bash,     "sh,bash",               "#",  "Skriptsprachen", RunMode::Shell,  "bash",    "bash:latest"},
        {"Zsh",          Lex::Bash,     "zsh",                   "#",  "Skriptsprachen", RunMode::Shell,  "zsh",     "bash:latest"},
        {"Fish",         Lex::Bash,     "fish",                  "#",  "Skriptsprachen", RunMode::Shell,  "fish",    "bash:latest"},
        {"Perl",         Lex::Perl,     "pl,pm,plx",             "#",  "Skriptsprachen", RunMode::Direct, "perl",    "perl:slim"},
        {"Ruby",         Lex::Ruby,     "rb,rake,gemspec",       "#",  "Skriptsprachen", RunMode::Direct, "ruby",    "ruby:slim"},
        {"PHP",          Lex::HTML,     "php,php3,php4,php5,phtml", "//", "Skriptsprachen", RunMode::Direct, "php",   "php:cli"},
        {"Lua",          Lex::Lua,      "lua",                   "--", "Skriptsprachen", RunMode::Direct, "lua",     "lua:alpine"},
        {"R",            Lex::Matlab,   "r,rmd",                 "#",  "Skriptsprachen", RunMode::Direct, "Rscript", "rocker/r-ver:latest"},
        {"Julia",        Lex::Matlab,   "jl",                    "#",  "Skriptsprachen", RunMode::Direct, "julia",   "julia:alpine"},
        {"Groovy",       Lex::Java,     "groovy,gvy",            "//", "Skriptsprachen", RunMode::None,   "",        ""},
        {"Dart",         Lex::Java,     "dart",                  "//", "Skriptsprachen", RunMode::Direct, "dart",    "dart:stable"},
        {"Kotlin",       Lex::Java,     "kt,kts",                "//", "Skriptsprachen", RunMode::None,   "",        ""},
        {"Scala",        Lex::Java,     "scala,sc",              "//", "Skriptsprachen", RunMode::None,   "",        ""},
        {"Clojure",      Lex::Perl,     "clj,cljs,edn",          ";",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"Elixir",       Lex::Ruby,     "ex,exs",                "#",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"Haskell",      Lex::CPP,      "hs,lhs",                "--", "Skriptsprachen", RunMode::None,   "",        ""},
        {"Erlang",       Lex::TCL,      "erl,hrl",               "%",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"F#",           Lex::CSharp,   "fs,fsx,fsi",            "//", "Skriptsprachen", RunMode::None,   "",        ""},
        {"OCaml",        Lex::Pascal,   "ml,mli",                "(*", "Skriptsprachen", RunMode::None,   "",        ""},
        {"Lisp",         Lex::Perl,     "lisp,cl,scm",           ";",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"Prolog",       Lex::TCL,      "pro,prolog",            "%",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"GDScript",     Lex::Python,   "gd",                    "#",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"Nim",          Lex::Python,   "nim,nims",              "#",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"Crystal",      Lex::Ruby,     "cr",                    "#",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"Awk",          Lex::Perl,     "awk",                   "#",  "Skriptsprachen", RunMode::Direct, "awk -f",  "gawk:latest"},
        {"Sed",          Lex::Bash,     "sed",                   "#",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"PowerShell",   Lex::Batch,    "ps1,psm1,psd1",         "#",  "Skriptsprachen", RunMode::Direct, "pwsh",    "mcr.microsoft.com/powershell:lts-alpine"},
        {"Batch",        Lex::Batch,    "bat,cmd",               "REM","Skriptsprachen", RunMode::None,   "",        "mcr.microsoft.com/windows/servercore:ltsc2022"},
        {"Vim Script",   Lex::Bash,     "vim,vimrc",             "\"", "Skriptsprachen", RunMode::None,   "",        ""},
        {"AutoHotkey",   Lex::Batch,    "ahk",                   ";",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"AutoIt",       Lex::Batch,    "au3",                   ";",  "Skriptsprachen", RunMode::None,   "",        ""},
        {"AppleScript",  Lex::Pascal,   "applescript,scpt",      "--", "Skriptsprachen", RunMode::None,   "",        ""},
        {"CoffeeScript", Lex::CoffeeScript,"coffee",             "#",  "Skriptsprachen", RunMode::Direct, "coffee",  "node:slim"},

        // ------------------------------------------------ Web & Markup
        {"HTML",         Lex::HTML,     "html,htm,xhtml",       "<!--", "Web & Markup", RunMode::None, "",      ""},
        {"CSS",          Lex::CSS,      "css",                   "/*", "Web & Markup", RunMode::None, "",         ""},
        {"SCSS",         Lex::CSS,      "scss",                  "//", "Web & Markup", RunMode::None, "",         ""},
        {"Sass",         Lex::CSS,      "sass",                  "//", "Web & Markup", RunMode::None, "",         ""},
        {"Less",         Lex::CSS,      "less",                  "//", "Web & Markup", RunMode::None, "",         ""},
        {"Stylus",       Lex::CSS,      "styl",                  "//", "Web & Markup", RunMode::None, "",         ""},
        {"XML",          Lex::XML,      "xml,xsl,xslt,svg,ui,glade,kml,plist,csproj,vcxproj,config,rss,atom", "<!--", "Web & Markup", RunMode::None, "", ""},
        {"XAML",         Lex::XML,      "xaml",                  "<!--", "Web & Markup", RunMode::None, "",       ""},
        {"JSON",         Lex::JSON,     "json,jsonc,ipynb,geojson", "//", "Web & Markup", RunMode::None, "",        "node:slim"},
        {"JSON5",        Lex::JSON,     "json5",                 "//", "Web & Markup", RunMode::None, "",        ""},
        {"YAML",         Lex::YAML,     "yaml,yml",              "#",  "Web & Markup", RunMode::None, "",         ""},
        {"Markdown",     Lex::Markdown, "md,markdown,mdx,mdown,mkd", "<!--", "Web & Markup", RunMode::None, "",       ""},
        {"QML",          Lex::JavaScript,"qml",                 "//", "Web & Markup", RunMode::None, "",         ""},
        {"Vue",          Lex::HTML,     "vue",                   "<!--", "Web & Markup", RunMode::None, "",       ""},
        {"Svelte",       Lex::HTML,     "svelte",                "<!--", "Web & Markup", RunMode::None, "",       ""},
        {"Blade",        Lex::HTML,     "blade.php",             "{{--", "Web & Markup", RunMode::None, "",     ""},
        {"Twig",         Lex::HTML,     "twig",                  "{#", "Web & Markup", RunMode::None, "",         ""},
        {"Pug",          Lex::HTML,     "pug,jade",              "//", "Web & Markup", RunMode::None, "",         ""},
        {"GraphQL",      Lex::JSON,     "graphql,gql",           "#",  "Web & Markup", RunMode::None, "",         ""},
        {"WebAssembly",  Lex::CPP,      "wat,wast",              ";;", "Web & Markup", RunMode::None, "",         ""},

        // ------------------------------------------------ System & Low-Level
        {"C",            Lex::CPP,      "c,h",                   "//", "System & Low-Level", RunMode::C,   "gcc",     "gcc:latest"},
        {"C++",          Lex::CPP,      "cpp,cc,cxx,c++,hpp,hh,hxx,ino,inl", "//", "System & Low-Level", RunMode::Cpp, "g++", "gcc:latest"},
        {"C#",           Lex::CSharp,   "cs",                    "//", "System & Low-Level", RunMode::None, "",        ""},
        {"Java",         Lex::Java,     "java",                  "//", "System & Low-Level", RunMode::Java, "java", "eclipse-temurin:21-jdk"},
        {"Go",           Lex::CPP,      "go",                    "//", "System & Low-Level", RunMode::Direct, "go run", "golang:alpine"},
        {"Rust",         Lex::CPP,      "rs",                    "//", "System & Low-Level", RunMode::None, "",        "rust:alpine"},
        {"Swift",        Lex::CPP,      "swift",                 "//", "System & Low-Level", RunMode::None, "",        "swift:slim"},
        {"Objective-C",  Lex::CPP,      "m,mm",                  "//", "System & Low-Level", RunMode::None, "",        ""},
        {"Zig",          Lex::CPP,      "zig",                   "//", "System & Low-Level", RunMode::None, "",        ""},
        {"Solidity",     Lex::CPP,      "sol",                   "//", "System & Low-Level", RunMode::None, "",        ""},
        {"Apex",         Lex::Java,     "cls,trigger",           "//", "System & Low-Level", RunMode::None, "",        ""},
        {"D",            Lex::D,        "d,di",                  "//", "System & Low-Level", RunMode::None, "",        ""},
        {"Ada",          Lex::CPP,      "adb,ads",               "--", "System & Low-Level", RunMode::None, "",        ""},
        {"ABAP",         Lex::SQL,      "abap",                  "*",  "System & Low-Level", RunMode::None, "",        ""},
        {"COBOL",        Lex::Properties,"cob,cbl,cpy",          "*",  "System & Low-Level", RunMode::None, "",        ""},
        {"Fortran",      Lex::Fortran,  "f90,f95,f03,f08,for,fpp", "!", "System & Low-Level", RunMode::None, "",      ""},
        {"Fortran 77",   Lex::Fortran77,"f,ftn",                "C",  "System & Low-Level", RunMode::None, "",        ""},
        {"Pascal",       Lex::Pascal,   "pas,pp,dpr,dfm,lfm",    "//", "System & Low-Level", RunMode::None, "",        ""},
        {"Delphi",       Lex::Pascal,   "dpr,dfm",               "//", "System & Low-Level", RunMode::None, "",        ""},
        {"Visual Basic", Lex::Pascal,   "vb,vbs",                "'",  "System & Low-Level", RunMode::None, "",        ""},
        {"Assembly x86 (NASM)", Lex::NASM, "asm",              ";",  "System & Low-Level", RunMode::None, "",        ""},
        {"Assembly (MASM)",    Lex::MASM, "masm",              ";",  "System & Low-Level", RunMode::None, "",        ""},
        {"Assembly (GAS)",     Lex::Asm,  "s,S",               "#",  "System & Low-Level", RunMode::None, "",        ""},
        {"Verilog",      Lex::Verilog,  "v,vg,svh",              "//", "System & Low-Level", RunMode::None, "",        ""},
        {"SystemVerilog",Lex::Verilog,  "sv",                    "//", "System & Low-Level", RunMode::None, "",        ""},
        {"VHDL",         Lex::VHDL,     "vhd,vhdl",              "--", "System & Low-Level", RunMode::None, "",        ""},
        {"IDL",          Lex::IDL,      "idl,odl",               "//", "System & Low-Level", RunMode::None, "",        ""},
        {"TeX / LaTeX",  Lex::TeX,      "tex,latex,sty,cls,bib", "%", "System & Low-Level", RunMode::None, "",        ""},

        // ------------------------------------------------ Daten & Konfiguration
        {"SQL",          Lex::SQL,      "sql",                   "--", "Daten & Konfiguration", RunMode::None, "",     ""},
        {"MySQL",        Lex::SQL,      "mysql",                 "--", "Daten & Konfiguration", RunMode::None, "",     ""},
        {"PostgreSQL",   Lex::SQL,      "pgsql,psql",            "--", "Daten & Konfiguration", RunMode::None, "",     ""},
        {"SQLite",       Lex::SQL,      "sqlite,sqlite3,db",     "--", "Daten & Konfiguration", RunMode::None, "",     ""},
        {"PL/SQL",       Lex::SQL,      "plsql",                 "--", "Daten & Konfiguration", RunMode::None, "",     ""},
        {"T-SQL",        Lex::SQL,      "tsql",                  "--", "Daten & Konfiguration", RunMode::None, "",     ""},
        {"INI",          Lex::Properties,"ini,cfg,conf,desktop,service,properties,reg,env", ";", "Daten & Konfiguration", RunMode::None, "", ""},
        {"TOML",         Lex::Properties,"toml",                 "#",  "Daten & Konfiguration", RunMode::None, "",     ""},
        {"Git Config",   Lex::Properties,"gitconfig,gitignore,gitattributes,editorconfig", "#", "Daten & Konfiguration", RunMode::None, "", ""},
        {"Dockerfile",   Lex::Makefile, "dockerfile",            "#",  "Daten & Konfiguration", RunMode::None, "",     ""},
        {"Terraform (HCL)", Lex::Properties, "tf,tfvars,hcl",     "#",  "Daten & Konfiguration", RunMode::None, "",     ""},
        {"Ansible",      Lex::YAML,     "ansible",               "#",  "Daten & Konfiguration", RunMode::None, "",     ""},
        {"Protobuf",     Lex::Properties,"proto",                "//", "Daten & Konfiguration", RunMode::None, "",     ""},
        {"Thrift",       Lex::IDL,      "thrift",                "//", "Daten & Konfiguration", RunMode::None, "",     ""},
        {"CSV",          Lex::None,     "csv,tsv",               "",   "Daten & Konfiguration", RunMode::None, "",     ""},
        {"Diff / Patch", Lex::Diff,     "diff,patch",            "",   "Daten & Konfiguration", RunMode::None, "",     ""},
        {"Hex-Datei",    Lex::Hex,      "hex",                   "",   "Daten & Konfiguration", RunMode::None, "",     ""},
        {"Intel HEX",    Lex::IntelHex, "ihex,igh",              "",   "Daten & Konfiguration", RunMode::None, "",     ""},
        {"TekHex",       Lex::TekHex,   "tek",                   "",   "Daten & Konfiguration", RunMode::None, "",     ""},
        {"S-Record",     Lex::SRec,     "srec,mot,s19,s28,s37",  "",   "Daten & Konfiguration", RunMode::None, "",     ""},
        {"Logdatei",     Lex::None,     "log",                   "",   "Daten & Konfiguration", RunMode::None, "",     ""},

        // ------------------------------------------------ Build & DevOps
        {"Makefile",     Lex::Makefile, "mak,mk",                "#",  "Build & DevOps", RunMode::None, "",          ""},
        {"CMake",        Lex::CMake,    "cmake",                 "#",  "Build & DevOps", RunMode::None, "",          ""},
        {"Ninja",        Lex::Makefile, "ninja",                 "#",  "Build & DevOps", RunMode::None, "",          ""},
        {"Bazel",        Lex::Python,   "bzl,bazel,build.bazel,workspace", "#", "Build & DevOps", RunMode::None, "",       ""},
        {"Gradle",       Lex::Java,     "gradle",                "//", "Build & DevOps", RunMode::None, "",          ""},
        {"Maven POM",    Lex::XML,      "pom",                   "<!--", "Build & DevOps", RunMode::None, "",       ""},
        {"Nix",          Lex::Bash,     "nix",                   "#",  "Build & DevOps", RunMode::None, "",          ""},
        {"Containerfile",Lex::Makefile, "containerfile",         "#",  "Build & DevOps", RunMode::None, "",          ""},
        {"systemd-Unit", Lex::Properties,"timer,mount,socket,target,path", "#", "Build & DevOps", RunMode::None, "", ""},

        // ------------------------------------------------ Wissenschaftlich
        {"MATLAB",       Lex::Matlab,   "m,matlab",              "%",  "Wissenschaftlich", RunMode::None, "",       ""},
        {"Octave",       Lex::Octave,   "octave",                "%",  "Wissenschaftlich", RunMode::None, "",       ""},
        {"Mathematica",  Lex::CPP,      "wl,m",                  "(*", "Wissenschaftlich", RunMode::None, "",       ""},
        {"Sage",         Lex::Python,   "sage",                  "#",  "Wissenschaftlich", RunMode::None, "",       ""},
        {"Scilab",       Lex::Matlab,   "sci,sce",               "//", "Wissenschaftlich", RunMode::None, "",       ""},
        {"Spice",        Lex::Spice,    "sp,spice,cir,net",      "*",  "Wissenschaftlich", RunMode::None, "",       ""},
        {"PostScript",   Lex::PostScript,"ps,eps,afm",           "%",  "Wissenschaftlich", RunMode::None, "",       ""},
        {"POV-Ray",      Lex::POV,      "pov,inc",               "//", "Wissenschaftlich", RunMode::None, "",       ""},
        {"AVS",          Lex::AVS,      "avs",                   "#",  "Wissenschaftlich", RunMode::None, "",       ""},

        // ------------------------------------------------ Sonstige
        {"TCL",          Lex::TCL,      "tcl,tk",                "#",  "Sonstige", RunMode::Direct, "tclsh", "tcl:alpine"},
        {"ActionScript", Lex::JavaScript,"as",                   "//", "Sonstige", RunMode::None, "",              ""},
        {"Smalltalk",    Lex::Pascal,   "st",                    "\"", "Sonstige", RunMode::None, "",              ""},
        {"Logo",         Lex::TCL,      "logo,lg",               ";",  "Sonstige", RunMode::None, "",              ""},
        {"Eiffel",       Lex::Pascal,   "e",                     "--", "Sonstige", RunMode::None, "",              ""},
        {"AVS UCD",      Lex::AVS,      "avs2",                  "#",  "Sonstige", RunMode::None, "",              ""},
    };
    return L;
}

// Look up a language by its display name.
inline const LangDef *findByName(const QString &name)
{
    for (const LangDef &d : languages())
        if (name == QLatin1String(d.name))
            return &d;
    return nullptr;
}

// Map a file path to a language via its extension (or special file names).
inline const LangDef *findByPath(const QString &path)
{
    static std::unordered_map<std::string, const LangDef *> extMap = [] {
        std::unordered_map<std::string, const LangDef *> m;
        for (const LangDef &d : languages()) {
            const QStringList parts = QString::fromLatin1(d.exts).split(QLatin1Char(','));
            for (const QString &p : parts) {
                const QString ext = p.trimmed();
                // first registration wins: ambiguous extensions (.m, .cls,
                // ...) are resolved deterministically in registry order
                if (!ext.isEmpty())
                    m.try_emplace(ext.toStdString(), &d);
            }
        }
        return m;
    }();

    const QString fileName = QFileInfo(path).fileName().toLower();
    // special file names without a reliable extension
    if (fileName == QLatin1String("makefile")
            || fileName.startsWith(QLatin1String("makefile."))
            || fileName == QLatin1String("gnumakefile"))
        return findByName(QStringLiteral("Makefile"));
    if (fileName == QLatin1String("dockerfile")
            || fileName.startsWith(QLatin1String("dockerfile."))
            || fileName == QLatin1String("containerfile"))
        return findByName(QStringLiteral("Dockerfile"));
    if (fileName == QLatin1String("cmakelists.txt"))
        return findByName(QStringLiteral("CMake"));
    if (fileName.endsWith(QLatin1String(".blade.php")))
        return findByName(QStringLiteral("Blade"));

    // multi-part extensions first (longest match wins)
    const auto itLong = extMap.find(fileName.toStdString());
    if (itLong != extMap.end())
        return itLong->second;
    const std::string ext = QFileInfo(path).suffix().toLower().toStdString();
    const auto it = extMap.find(ext);
    return it == extMap.end() ? nullptr : it->second;
}

// Line-comment token for a language name ("" when undefined).
inline QString commentToken(const QString &name)
{
    const LangDef *d = findByName(name);
    return d ? QLatin1String(d->comment) : QString();
}

} // namespace npplx
