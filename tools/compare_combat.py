"""Compare two equal-duration get_wram_trace captures from the same save."""
import argparse
from collections import defaultdict
import json
from pathlib import Path


def load_trace(path):
    data = json.loads(path.read_text(encoding="utf-8"))
    if "error" in data:
        raise ValueError(data["error"])
    if not data.get("log") or data["entries"] != len(data["log"]):
        raise ValueError(f"{path}: captura vazia ou truncada. Ajuste o intervalo.")
    events = defaultdict(list)
    for row in data["log"]:
        key = (int(row["adr"], 16), int(row["pc"], 16), row["w"])
        events[key].append((row["f"], int(row["old"], 16), int(row["val"], 16)))
    return data["ranges"], events


def compare(before, after):
    ranges, idle = load_trace(before)
    other_ranges, action = load_trace(after)
    if ranges != other_ranges:
        raise ValueError("Use os mesmos intervalos de WRAM nas duas capturas.")
    for addr, pc, width in sorted(idle.keys() | action.keys()):
        key = addr, pc, width
        a, b = idle[key], action[key]
        if a != b:
            index = next((i for i, pair in enumerate(zip(a, b)) if pair[0] != pair[1]),
                         min(len(a), len(b)))
            def event(rows):
                if index == len(rows):
                    return "-"
                frame, old, new = rows[index]
                return f"f{frame} {old:04X}->{new:04X}"
            yield f"${0x7e0000 + addr:06X} PC=${pc:06X} w={width}  {event(a)} | {event(b)}"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("idle", type=Path)
    parser.add_argument("action", type=Path)
    args = parser.parse_args()
    try:
        for line in compare(args.idle, args.action):
            print(line)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.error(str(exc))
