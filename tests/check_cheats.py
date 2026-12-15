"""Run the native cheat probe without a ROM on Linux with initialized submodules."""
from configparser import ConfigParser
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
runner = root / "snesrecomp/runner/src"
config = ConfigParser()
config.read_string("[rom]\n" + (root / "rom_identity.txt").read_text("utf8"))
rom = config["rom"]
flags = [f"-I{runner}", f"-I{root / 'recomp-ui/src'}", "-I.",
         "-DRECOMP_LAUNCHER=1", "-DSNESRECOMP_SDL3=1"]


def run(*args):
    subprocess.run(args, cwd=work, check=True)


with tempfile.TemporaryDirectory(prefix="mmpr-test-") as folder:
    work = Path(folder)
    shutil.copytree(root / "mods/preloaded/packages", work / "mods/preloaded/packages")
    (work / "snesrecomp_rom_identity.h").write_text(
        f'#define SNESRECOMP_ROM_GAME_ID "{rom["game_id"]}"\n'
        f'#define SNESRECOMP_ROM_EXPECTED_SHA256 "{rom["expected_sha256"]}"\n', "ascii")
    objects = []
    for src in [root / "tests/cheat_host.c", root / "tests/cheat_probe.c",
                root / "src/arena.c", root / "src/cheats.c", runner / "sha256.c", runner / "crc32.c",
                runner / "rom_identity.c", runner / "sha1.c"]:
        obj = src.stem + ".o"
        run("cc", *flags, "-c", src, "-o", obj)
        objects.append(obj)
    run("c++", "-std=c++20", *flags, runner / "mod_runtime.cpp",
        *objects, "-o", "cheats.exe")
    run(work / "cheats.exe", "mods/preloaded")
