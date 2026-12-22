#!/usr/bin/env python3
import hashlib
import importlib.util
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent
SCRIPT = HERE / "npplx-notepadpp.py"
SPEC = importlib.util.spec_from_file_location("npplx_notepadpp", SCRIPT)
compat = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(compat)


def synthetic_dll(path, machine=0x8664, characteristics=0x2000, magic=0x20B):
    data = bytearray(2048)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<H", data, 0x84, machine)
    struct.pack_into("<H", data, 0x96, characteristics)
    struct.pack_into("<H", data, 0x98, magic)
    path.write_bytes(data)


class CompatTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="npplx-compat-test-")
        self.root = Path(self.temporary.name) / "root"
        self.env = os.environ.copy()
        self.env["NPPLX_WINE_ROOT"] = str(self.root)
        self.env_patch = mock.patch.dict(os.environ, {"NPPLX_WINE_ROOT": str(self.root)})
        self.env_patch.start()
        for name in ("NPPLX_WINE_BIN", "NPPLX_WINE_RUNTIME_ROOT"):
            os.environ.pop(name, None)
            self.env.pop(name, None)

    def tearDown(self):
        self.env_patch.stop()
        self.temporary.cleanup()

    def run_cli(self, *arguments, expected=0):
        result = subprocess.run(
            [sys.executable, str(SCRIPT), *map(str, arguments)],
            env=self.env, capture_output=True, text=True, timeout=15, check=False,
        )
        self.assertEqual(result.returncode, expected, result.stdout + result.stderr)
        return result

    def make_portable(self):
        app = self.root / "app"
        app.mkdir(parents=True)
        (app / "notepad++.exe").write_bytes(b"MZ test portable")
        return app

    def test_version_without_portable(self):
        result = self.run_cli("version")
        self.assertIn("npplx-notepadpp 1.1.0", result.stdout)
        self.assertIn("not installed", result.stdout)

    def test_symlink_components_are_refused(self):
        target = Path(self.temporary.name) / "target"
        target.mkdir()
        link = Path(self.temporary.name) / "link"
        link.symlink_to(target, target_is_directory=True)
        with self.assertRaises(compat.CompatError):
            compat.safe_path(link / "child")

    def test_single_dll_install_is_hashed_and_idempotent(self):
        self.make_portable()
        source = Path(self.temporary.name) / "TestPlugin.dll"
        synthetic_dll(source)
        first = self.run_cli("install-plugin", source)
        destination = self.root / "app" / "plugins" / "TestPlugin" / "TestPlugin.dll"
        self.assertIn("Installed:", first.stdout)
        self.assertEqual(destination.read_bytes(), source.read_bytes())
        expected_hash = hashlib.sha256(source.read_bytes()).hexdigest()
        self.assertIn(expected_hash, first.stdout)
        second = self.run_cli("install-plugin", source)
        self.assertIn("Already installed:", second.stdout)
        listing = self.run_cli("plugins")
        self.assertIn("TestPlugin/TestPlugin.dll", listing.stdout)
        self.assertIn(expected_hash, listing.stdout)

    def test_different_dll_is_not_overwritten(self):
        self.make_portable()
        source = Path(self.temporary.name) / "TestPlugin.dll"
        synthetic_dll(source)
        self.run_cli("install-plugin", source)
        destination = self.root / "app" / "plugins" / "TestPlugin" / "TestPlugin.dll"
        original = destination.read_bytes()
        data = bytearray(source.read_bytes())
        data[-1] ^= 0xFF
        source.write_bytes(data)
        result = self.run_cli("install-plugin", source, expected=1)
        self.assertIn("Refusing to overwrite", result.stderr)
        self.assertEqual(destination.read_bytes(), original)

    def test_x86_and_non_dll_are_refused(self):
        self.make_portable()
        x86 = Path(self.temporary.name) / "OldPlugin.dll"
        synthetic_dll(x86, machine=0x14C, magic=0x10B)
        self.assertIn("AMD64", self.run_cli("install-plugin", x86, expected=1).stderr)
        executable = Path(self.temporary.name) / "NotDll.dll"
        synthetic_dll(executable, characteristics=0x0002)
        self.assertIn("not marked as a DLL", self.run_cli("install-plugin", executable, expected=1).stderr)

    def test_source_symlink_is_refused(self):
        self.make_portable()
        source = Path(self.temporary.name) / "TestPlugin.dll"
        synthetic_dll(source)
        link = Path(self.temporary.name) / "LinkPlugin.dll"
        link.symlink_to(source)
        self.assertIn("Symlink", self.run_cli("install-plugin", link, expected=1).stderr)

    def make_ambience(self):
        self.make_portable()
        plugin = self.root / "app" / "plugins" / "NppAmbience" / "NppAmbience.dll"
        plugin.parent.mkdir(parents=True)
        plugin.write_bytes(b"MZ NppAmbience test marker")
        return plugin

    def make_wine_runtime(self):
        runtime = Path(self.temporary.name) / "runtime"
        binary = runtime / "opt" / "wine-staging" / "bin" / "wine"
        binary.parent.mkdir(parents=True)
        binary.write_bytes(b"test wine")
        binary.chmod(0o755)
        return runtime, binary

    def test_ambience_uses_managed_staging_runtime(self):
        self.make_ambience()
        runtime, binary = self.make_wine_runtime()
        with mock.patch.dict(os.environ, {"NPPLX_WINE_RUNTIME_ROOT": str(runtime)}):
            self.assertEqual(compat.wine_binary(), binary)

    def test_ambience_missing_runtime_names_setup_command(self):
        self.make_ambience()
        missing = Path(self.temporary.name) / "missing-runtime"
        with mock.patch.dict(os.environ, {"NPPLX_WINE_RUNTIME_ROOT": str(missing)}):
            with self.assertRaisesRegex(compat.CompatError, "setup-ambience"):
                compat.wine_binary()

    def test_generic_launch_honours_explicit_wine_binary(self):
        self.make_portable()
        binary = Path(self.temporary.name) / "wine-custom"
        binary.write_bytes(b"test wine")
        with mock.patch.dict(os.environ, {"NPPLX_WINE_BIN": str(binary)}):
            self.assertEqual(compat.wine_binary(), binary)

    def test_system_wine_symlink_is_resolved_before_policy_check(self):
        self.make_portable()
        binary_dir = Path(self.temporary.name) / "bin"
        binary_dir.mkdir()
        actual = binary_dir / "wine-stable"
        actual.write_bytes(b"test wine")
        actual.chmod(0o755)
        (binary_dir / "wine").symlink_to(actual.name)
        with mock.patch.dict(os.environ, {"PATH": str(binary_dir)}):
            self.assertEqual(compat.wine_binary(), actual)


if __name__ == "__main__":
    unittest.main(verbosity=2)
