"""Check the actual Windows release archive, including reused build outputs."""
import sys
from pathlib import Path
from zipfile import ZipFile

GAME = "mightymorphinpowerrangersthemoviesnesrecomp.exe"
ROOT = Path(__file__).resolve().parents[1]
MODS = ("mmpr.arena", "mmpr.cheats")


def check(path):
    with ZipFile(path) as archive:
        files = {name.lower(): name for name in archive.namelist()}
        errors = []
        for package in MODS:
            folder = ROOT / "mods/preloaded/packages" / package
            manifests = list(folder.glob("*/manifest.toml"))
            if not manifests:
                errors.append(f"missing source manifest for {package}")
            for manifest in manifests:
                member = manifest.relative_to(ROOT).as_posix()
                expected = manifest.read_bytes()
                if not expected or member not in files or archive.read(files[member]) != expected:
                    errors.append(f"missing or outdated {member}")
        for name in (GAME, "msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll"):
            if name not in files or not archive.getinfo(files[name]).file_size:
                errors.append(f"missing or empty {name}")
        if any(name.endswith((".sfc", ".smc", ".rom")) for name in files):
            errors.append("ROM in archive")
        if GAME in files:
            exe = archive.read(files[GAME])
            for plugin in (b"mmpr.arena.boss_p1", b"mmpr.arena.boss_p2", b"mmpr.cheat42"):
                if plugin + b"\0" not in exe:
                    errors.append(f"missing native plugin {plugin.decode()}")
            if b"This is a setup build with no recompiled game code." in exe:
                errors.append("setup host cannot run the game")
            for flag in ("--validate-rom", "--import-rom"):
                if flag.encode("utf-16le") not in exe:
                    errors.append(f"missing retail command {flag}")
        if errors:
            raise ValueError(", ".join(errors))
        if archive.testzip():
            raise ValueError("corrupt ZIP member")


if __name__ == "__main__":
    try:
        check(sys.argv[1])
    except ValueError as error:
        sys.exit(str(error))
