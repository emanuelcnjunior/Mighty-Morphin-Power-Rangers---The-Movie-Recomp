"""ROM-free regression tests for the Windows portable package."""
from io import BytesIO
from pathlib import Path
import sys
import unittest
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "installer"))
from check_portable import GAME, check


class TestPortable(unittest.TestCase):
    def setUp(self):
        self.files = {
            GAME: "--validate-rom\0--import-rom".encode("utf-16le"),
            "MSVCP140.dll": b"crt",
            "vcruntime140.dll": b"crt",
            "vcruntime140_1.dll": b"crt",
        }

    def archive(self):
        buf = BytesIO()
        with ZipFile(buf, "w") as package:
            for name, data in self.files.items():
                package.writestr(name, data)
        return buf

    def test_retail(self):
        check(self.archive())

    def test_setup_host(self):
        self.files[GAME] = b"This is a setup build with no recompiled game code."
        with self.assertRaisesRegex(ValueError, "setup host"):
            check(self.archive())

    def test_missing_runtime(self):
        del self.files["vcruntime140_1.dll"]
        with self.assertRaisesRegex(ValueError, "vcruntime140_1"):
            check(self.archive())

    def test_missing_import(self):
        self.files[GAME] = "--validate-rom".encode("utf-16le")
        with self.assertRaisesRegex(ValueError, "import-rom"):
            check(self.archive())

    def test_forbidden_input(self):
        self.files["data/game.SFC"] = b"fake"
        with self.assertRaisesRegex(ValueError, "ROM in archive"):
            check(self.archive())


if __name__ == "__main__":
    unittest.main()
