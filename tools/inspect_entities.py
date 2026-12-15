"""Inspect MMPR USA entity dispatch from a local ROM and optional WRAM trace."""
import argparse
from configparser import ConfigParser
from hashlib import sha256
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SLOTS = range(8, 0x48, 4)


def read_rom(path):
    config = ConfigParser()
    config.read_string("[rom]\n" + (ROOT / "rom_identity.txt").read_text("utf8"))
    image = path.read_bytes()
    if sha256(image).hexdigest() != config["rom"]["expected_sha256"]:
        raise ValueError("ROM incompatível com a revisão USA do projeto")
    return image


def handler(image, entity):
    # The object type is a byte offset into a table of 16-bit pointers.
    bank, base = (2, 0x8014) if entity & 0x8000 else (1, 0x8199)
    index = entity & 0x7fff
    offset = bank * 0x8000 + base - 0x8000 + index
    if not entity:
        return "inativo"
    if index % 2 or base + index >= 0xffff:
        return "índice suspeito"
    pc = int.from_bytes(image[offset:offset + 2], "little")
    return f"${bank:02X}:{pc:04X}" if pc >= 0x8000 else "ponteiro suspeito"


def inspect(image, trace):
    rows = trace.get("log", [])
    if not rows or len(rows) != trace.get("entries"):
        raise ValueError("Captura vazia ou truncada")
    for row in rows:
        addr = int(row["adr"], 16)
        value = int(row["val"], 16)
        if addr - 0xf00 in SLOTS:
            slot = addr - 0xf00
            info = handler(image, value) if row["w"] == 2 else "escrita parcial"
            detail = f"tipo={value:04X} destino={info}"
        elif addr - 0x1b32 in SLOTS:
            slot = addr - 0x1b32
            detail = f"HP? {row['old']} -> {row['val']}"
        else:
            continue
        yield f"f{row['f']} X={slot:02X} PC={row['pc']} {detail}"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", type=Path, default=ROOT / "rom/mmpr-usa.sfc")
    parser.add_argument("trace", type=Path, nargs="?")
    args = parser.parse_args()
    try:
        image = read_rom(args.rom)
        if args.trace:
            for line in inspect(image, json.loads(args.trace.read_text("utf8"))):
                print(line)
        else:
            print(f"ROM USA OK. {len(SLOTS)} posições. Tabelas em $01:8199 e $02:8014.")
    except (OSError, KeyError, ValueError, TypeError) as error:
        parser.error(str(error))
