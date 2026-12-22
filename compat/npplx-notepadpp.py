#!/usr/bin/env python3
"""Isolated Notepad++ portable/Wine launcher and single-DLL plugin installer.

Original Notepad++ plugins remain Windows binaries. They run inside the
portable Notepad++ process under Wine, never inside the Qt NppLX process.
NppAmbience by Konsales selects its hash-pinned, user-local Wine Staging runtime.
Only Python's standard library is used; no shell command is interpolated.
"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile

LAUNCHER_VERSION = "1.1.0"
AMBIENCE_VERSION = "1.0.0"
WINE_STAGING_VERSION = "11.23"
MAX_DLL_BYTES = 64 * 1024 * 1024
PLUGIN_NAME = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,127}$")


class CompatError(RuntimeError):
    pass


def safe_path(value):
    """Return an absolute path, rejecting every existing symlink component."""
    path = Path(os.path.abspath(os.path.expanduser(os.fspath(value))))
    current = Path(path.anchor)
    for part in path.parts[1:]:
        current = current / part
        if current.is_symlink():
            raise CompatError(f"Symlink in compatibility path: {current}")
    return path


def ensure_directory(value):
    path = safe_path(value)
    path.mkdir(parents=True, exist_ok=True)
    return safe_path(path)


def wine_root():
    configured = os.environ.get("NPPLX_WINE_ROOT")
    return safe_path(configured or "~/.local/share/npplx/notepadpp-wine")


def app_dir():
    return safe_path(wine_root() / "app")


def wine_prefix():
    return safe_path(wine_root() / "prefix")


def ambience_dll():
    return safe_path(app_dir() / "plugins" / "NppAmbience" / "NppAmbience.dll")


def ambience_installed():
    return ambience_dll().is_file()


def managed_wine_root():
    configured = os.environ.get("NPPLX_WINE_RUNTIME_ROOT")
    return safe_path(
        configured or f"~/.local/share/npplx/wine-staging-{WINE_STAGING_VERSION}"
    )


def wine_binary():
    configured = os.environ.get("NPPLX_WINE_BIN")
    if configured:
        binary = safe_path(configured)
        if not binary.is_file():
            raise CompatError(f"Configured Wine binary is not a file: {binary}")
        return binary
    if ambience_installed():
        binary = safe_path(
            managed_wine_root() / "opt" / "wine-staging" / "bin" / "wine"
        )
        if not binary.is_file():
            raise CompatError(
                f"NppAmbience requires the isolated Wine Staging {WINE_STAGING_VERSION} "
                "runtime for DirectComposition; run npplx-notepadpp setup-ambience"
            )
        return binary
    system = shutil.which("wine")
    if not system:
        raise CompatError("Wine is not installed")
    try:
        # Distribution wrappers such as /usr/bin/wine -> /etc/alternatives/wine
        # are legitimate; resolve them before applying the symlink policy.
        resolved = Path(system).resolve(strict=True)
    except (OSError, RuntimeError) as error:
        raise CompatError(f"Cannot resolve Wine binary {system}: {error}") from error
    return safe_path(resolved)


def wine_env():
    env = os.environ.copy()
    binary = wine_binary()
    env.update({
        "WINEPREFIX": str(ensure_directory(wine_prefix())),
        "WINEARCH": "win64",
        "WINEDLLOVERRIDES": "winemenubuilder.exe=d",
        "WINEDEBUG": "-all",
        "PATH": str(binary.parent) + os.pathsep + env.get("PATH", ""),
    })
    return env


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def portable_version():
    version_file = safe_path(app_dir() / "version.json")
    if not version_file.is_file():
        return None
    try:
        data = json.loads(version_file.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise CompatError(f"Invalid portable version.json: {error}") from error
    if not isinstance(data, dict) or not isinstance(data.get("version"), str):
        raise CompatError("Invalid portable version.json structure")
    return data


def require_portable():
    executable = safe_path(app_dir() / "notepad++.exe")
    if not executable.is_file():
        raise CompatError(
            "Portable Notepad++ is not installed; run npplx-notepadpp setup first"
        )
    return executable


def command_version(_args):
    print(f"npplx-notepadpp {LAUNCHER_VERSION}")
    version = portable_version()
    if version:
        print(f"Notepad++ portable {version['version']}")
    else:
        print("Notepad++ portable: not installed")
    if ambience_installed():
        print(f"NppAmbience {AMBIENCE_VERSION} by Konsales: installed")
    else:
        print("NppAmbience by Konsales: not installed")
    try:
        wine = wine_binary()
    except CompatError as error:
        print(f"Wine: {error}")
        return 0
    print(f"Wine binary: {wine}")
    try:
        result = subprocess.run(
            [str(wine), "--version"], capture_output=True, text=True,
            timeout=10, check=False,
        )
        print(result.stdout.strip() or result.stderr.strip())
    except (OSError, subprocess.TimeoutExpired) as error:
        print(f"Wine version unavailable: {error}")
    return 0


def find_installer():
    configured = os.environ.get("NPPLX_WINE_INSTALLER")
    script = Path(__file__).resolve().parent
    candidates = []
    if configured:
        candidates.append(Path(configured))
    candidates.extend((
        script / "install-notepadpp-wine.sh",
        script.parent / "share" / "npplx" / "compat" / "install-notepadpp-wine.sh",
    ))
    for candidate in candidates:
        candidate = safe_path(candidate)
        if candidate.is_file():
            return candidate
    raise CompatError("Wine installer script not found")


def command_setup(_args):
    installer = find_installer()
    root = ensure_directory(wine_root())
    log_path = root / "setup.log"
    env = os.environ.copy()
    env["NPPLX_WINE_ROOT"] = str(root)
    with log_path.open("ab") as log:
        process = subprocess.Popen(
            ["bash", str(installer)], env=env, cwd=str(root),
            stdout=log, stderr=subprocess.STDOUT, start_new_session=True,
        )
    print(f"Wine setup started (PID {process.pid}); log: {log_path}")
    return 0


def find_ambience_installer():
    configured = os.environ.get("NPPLX_AMBIENCE_INSTALLER")
    script = Path(__file__).resolve().parent
    candidates = []
    if configured:
        candidates.append(Path(configured))
    candidates.extend((
        script / "install-nppambience-wine.sh",
        script.parent / "share" / "npplx" / "compat" / "install-nppambience-wine.sh",
    ))
    for candidate in candidates:
        candidate = safe_path(candidate)
        if candidate.is_file():
            return candidate
    raise CompatError("NppAmbience installer script not found")


def command_setup_ambience(_args):
    installer = find_ambience_installer()
    root = ensure_directory(wine_root())
    log_path = root / "ambience-setup.log"
    env = os.environ.copy()
    env["NPPLX_WINE_ROOT"] = str(root)
    env["NPPLX_WINE_LAUNCHER"] = str(Path(__file__).resolve())
    with log_path.open("ab") as log:
        process = subprocess.Popen(
            ["bash", str(installer)], env=env, cwd=str(root),
            stdout=log, stderr=subprocess.STDOUT, start_new_session=True,
        )
    print(f"NppAmbience setup started (PID {process.pid}); log: {log_path}")
    return 0


def windows_path(path, env):
    winepath = shutil.which("winepath", path=env.get("PATH"))
    if not winepath:
        raise CompatError("winepath is required to open documents")
    result = subprocess.run(
        [winepath, "-w", str(path)], env=env, capture_output=True,
        text=True, timeout=15, check=False,
    )
    if result.returncode != 0 or not result.stdout.strip():
        raise CompatError(f"winepath failed for {path}: {result.stderr.strip()}")
    return result.stdout.strip()


def command_launch(paths):
    executable = require_portable()
    root = ensure_directory(wine_root())
    binary = wine_binary()
    env = wine_env()
    documents = []
    for value in paths:
        path = Path(value).expanduser().resolve(strict=True)
        if not path.is_file():
            raise CompatError(f"Document is not a regular file: {path}")
        documents.append(windows_path(path, env))
    log_path = root / "launcher.log"
    with log_path.open("ab") as log:
        process = subprocess.Popen(
            [str(binary), str(executable), *documents],
            env=env, cwd=str(app_dir()), stdout=log,
            stderr=subprocess.STDOUT, start_new_session=True,
        )
    print(f"Notepad++ started under Wine (PID {process.pid}); log: {log_path}")
    return 0


def plugins_dir():
    require_portable()
    return safe_path(app_dir() / "plugins")


def command_plugins_dir(_args):
    print(plugins_dir())
    return 0


def command_open_plugins(_args):
    directory = ensure_directory(plugins_dir())
    opener = shutil.which("xdg-open")
    if opener:
        subprocess.Popen([opener, str(directory)], start_new_session=True)
    print(directory)
    return 0


def command_plugins(_args):
    directory = ensure_directory(plugins_dir())
    found = False
    for dll in sorted(directory.glob("*/*.dll")):
        dll = safe_path(dll)
        if dll.is_file():
            found = True
            print(f"{dll.relative_to(directory)}\t{sha256(dll)}")
    if not found:
        print("No plugins installed")
    return 0


def validate_dll(value):
    path = safe_path(value)
    if not path.is_file():
        raise CompatError(f"Plugin is not a regular file: {path}")
    size = path.stat().st_size
    if size < 512 or size > MAX_DLL_BYTES:
        raise CompatError("Plugin must be a PE DLL between 512 bytes and 64 MiB")
    if path.suffix.lower() != ".dll":
        raise CompatError("Plugin filename must end in .dll")
    stem = path.stem
    if not PLUGIN_NAME.fullmatch(stem):
        raise CompatError(
            "Plugin basename must match [A-Za-z0-9][A-Za-z0-9._-]{0,127}"
        )
    with path.open("rb") as handle:
        data = handle.read(1024 * 1024)
    if data[:2] != b"MZ" or len(data) < 64:
        raise CompatError("Plugin has no MZ/PE header")
    pe_offset = struct.unpack_from("<I", data, 0x3C)[0]
    if pe_offset + 26 > len(data) or data[pe_offset:pe_offset + 4] != b"PE\0\0":
        raise CompatError("Plugin has no valid PE signature")
    machine = struct.unpack_from("<H", data, pe_offset + 4)[0]
    characteristics = struct.unpack_from("<H", data, pe_offset + 22)[0]
    optional_magic = struct.unpack_from("<H", data, pe_offset + 24)[0]
    if machine != 0x8664 or optional_magic != 0x20B:
        raise CompatError("Only 64-bit PE32+ DLLs (AMD64) are supported")
    if not characteristics & 0x2000:
        raise CompatError("PE image is not marked as a DLL")
    return path, stem


def command_install_plugin(values):
    if len(values) != 1:
        raise CompatError("install-plugin expects exactly one DLL")
    source, stem = validate_dll(values[0])
    require_portable()
    directory = ensure_directory(plugins_dir() / stem)
    destination = safe_path(directory / f"{stem}.dll")
    source_hash = sha256(source)
    if destination.exists():
        if not destination.is_file():
            raise CompatError(f"Plugin destination is not regular: {destination}")
        if sha256(destination) == source_hash:
            print(f"Already installed: {destination}")
            return 0
        raise CompatError(f"Refusing to overwrite different plugin: {destination}")
    temporary_name = None
    try:
        with tempfile.NamedTemporaryFile(dir=directory, delete=False) as temporary:
            temporary_name = temporary.name
            with source.open("rb") as input_file:
                shutil.copyfileobj(input_file, temporary, 1024 * 1024)
            temporary.flush()
            os.fsync(temporary.fileno())
        temporary_path = safe_path(temporary_name)
        if sha256(temporary_path) != source_hash:
            raise CompatError("Plugin copy hash mismatch")
        os.replace(temporary_path, destination)
        temporary_name = None
    finally:
        if temporary_name:
            try:
                os.unlink(temporary_name)
            except FileNotFoundError:
                pass
    print(f"Installed: {destination}\nSHA-256: {source_hash}")
    return 0


def main(argv=None):
    arguments = list(sys.argv[1:] if argv is None else argv)
    if arguments and arguments[0] in ("--version", "-v"):
        arguments[0] = "version"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", nargs="?", default="launch", choices=(
        "launch", "setup", "setup-ambience", "version", "install-plugin", "plugins",
        "plugins-dir", "open-plugins",
    ))
    parser.add_argument("paths", nargs="*")
    args = parser.parse_args(arguments)
    if args.command == "version":
        return command_version(args.paths)
    if args.command == "setup":
        return command_setup(args.paths)
    if args.command == "setup-ambience":
        return command_setup_ambience(args.paths)
    if args.command == "launch":
        return command_launch(args.paths)
    if args.command == "install-plugin":
        return command_install_plugin(args.paths)
    if args.command == "plugins":
        return command_plugins(args.paths)
    if args.command == "plugins-dir":
        return command_plugins_dir(args.paths)
    if args.command == "open-plugins":
        return command_open_plugins(args.paths)
    return 2


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (CompatError, OSError, subprocess.TimeoutExpired) as error:
        print(f"Error: {error}", file=sys.stderr)
        raise SystemExit(1)
