"""Check the actual Windows release archive, including reused build outputs."""
import sys
from zipfile import ZipFile

GAME = "mightymorphinpowerrangersthemoviesnesrecomp.exe"


def check(path):
    with ZipFile(path) as archive:
        files = {name.lower(): name for name in archive.namelist()}
        errors = []
        for name in (GAME, "msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll"):
            if name not in files or not archive.getinfo(files[name]).file_size:
                errors.append(f"missing or empty {name}")
        if any(name.endswith((".sfc", ".smc", ".rom")) for name in files):
            errors.append("ROM in archive")
        if GAME in files:
            exe = archive.read(files[GAME])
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
