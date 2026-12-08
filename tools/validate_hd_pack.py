"""Validate HD replacement PNG paths and dimensions (Python 3, no dependencies)."""
import argparse
import struct
from pathlib import Path

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="data/hd-sprites directory")
    args = parser.parse_args()
    if not args.root.is_dir():
        parser.error("pack directory does not exist")
    count = errors = 0
    for path in sorted(args.root.rglob("*.png")):
        count += 1
        try:
            parts = path.relative_to(args.root).parts
            if len(parts) != 5 or not all(p.isdecimal() for p in (*parts[:-1], path.stem)):
                raise ValueError("expected version/category/id/phase/frame.png")
            with path.open("rb") as stream:
                header = stream.read(33)
            if len(header) != 33 or header[:8] != b"\x89PNG\r\n\x1a\n" or header[12:16] != b"IHDR":
                raise ValueError("invalid PNG header")
            width, height, depth, color = struct.unpack(">IIBB", header[16:26])
            if not width or not height or width % 64 or height % 64:
                raise ValueError("dimensions must be positive multiples of 64")
            if depth != 8 or color != 6:
                raise ValueError("export as 8-bit RGBA PNG")
        except (OSError, ValueError, struct.error) as exc:
            errors += 1
            print(f"{path}: {exc}")
    print(f"{count} PNGs checked; {errors} errors")
    if not count:
        print("No replacement artwork found")
    return int(bool(errors or not count))

if __name__ == "__main__":
    raise SystemExit(main())
