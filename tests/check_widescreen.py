"""Compare native PPM captures of tests/street.script from the desktop host."""
import csv
from pathlib import Path
import sys


def captures(folder):
    frames = {}
    with (folder / "presents.csv").open(newline="") as stream:
        for row in csv.DictReader(stream):
            # Skip the turbo indicator and its fade after turning turbo off.
            frame = int(row["frame"])
            if 1600 <= frame <= 1720:
                frames[frame] = folder / f"present_{int(row['present']):06d}.ppm"
    return frames


def pixels(path, width):
    magic, dims, depth, data = path.read_bytes().split(b"\n", 3)
    if (magic, dims, depth) != (b"P6", f"{width} 224".encode(), b"255"):
        raise ValueError(f"{path}: expected {width}x224 RGB")
    if len(data) != width * 224 * 3:
        raise ValueError(f"{path}: unexpected image length")
    return data


def compare(normal, wide):
    left, right = captures(normal), captures(wide)
    if not left or left.keys() != right.keys():
        raise ValueError("Expected matching captures between frames 1600 and 1720")
    for frame, path in left.items():
        original = pixels(path, 256)
        expanded = pixels(right[frame], 342)
        margins = [bytearray(), bytearray()]
        for y in range(224):
            row = expanded[y*1026:(y+1)*1026]
            if row[129:-129] != original[y*768:(y+1)*768]:
                raise ValueError(f"Frame {frame}, row {y}: native area changed")
            margins[0].extend(row[:129])
            margins[1].extend(row[-129:])
        if not all(any(edge) for edge in margins):
            raise ValueError(f"Frame {frame}: blank margin")
    print(f"{len(left)} matching frames with visible margins")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: python tests/check_widescreen.py NORMAL_DIR WIDE_DIR")
    compare(Path(sys.argv[1]), Path(sys.argv[2]))
