"""Prepare an editable 2x RGBA frame from an exported original PNG."""
import argparse
from pathlib import Path
from PIL import Image

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("root", type=Path)
    for name in ("version", "category", "appearance", "phase", "frame"):
        parser.add_argument(name, type=int)
    args = parser.parse_args()
    ids = (args.version, args.category, args.appearance, args.phase, args.frame)
    if any(n < 0 for n in ids):
        parser.error("identifiers must be nonnegative")
    with Image.open(args.source) as original:
        image = original.convert("RGBA")
    if image.width % 32 or image.height % 32:
        parser.error("source must be a complete logical frame, in multiples of 32")
    target = args.root.joinpath(*(str(n) for n in ids[:-1]), f"{ids[-1]}.png")
    if target.exists():
        parser.error(f"refusing to overwrite existing artwork: {target}")
    target.parent.mkdir(parents=True, exist_ok=True)
    image.resize((image.width * 2, image.height * 2), Image.Resampling.NEAREST).save(target)
    print(f"Editable template: {target} (not remastered artwork)")

if __name__ == "__main__":
    main()
