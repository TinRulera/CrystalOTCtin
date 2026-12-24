"""Split ThingType::exportImage sheets into original logical frames."""
import argparse
from pathlib import Path
from PIL import Image

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path)
    p.add_argument("output", type=Path)
    for name in ("width", "height", "patterns_x", "patterns_y", "patterns_z", "layers", "phases"):
        p.add_argument(name, type=int)
    p.add_argument("--templates", action="store_true", help="double frames to editable HD canvases")
    a = p.parse_args()
    if min(a.width, a.height, a.patterns_x, a.patterns_y, a.patterns_z, a.layers, a.phases) < 1:
        p.error("all dimensions and counts must be positive")
    w, h = a.width * 32, a.height * 32
    with Image.open(a.source) as source:
        sheet = source.convert("RGBA")
    expected = (w * a.patterns_x * a.layers, h * a.patterns_y * a.phases * a.patterns_z)
    if sheet.size != expected:
        p.error(f"expected sheet {expected}, got {sheet.size}")
    a.output.mkdir(parents=True, exist_ok=True)
    for phase in range(a.phases):
        for layer in range(a.layers):
            for z in range(a.patterns_z):
                for y in range(a.patterns_y):
                    for x in range(a.patterns_x):
                        left = w * (x + a.patterns_x * layer)
                        top = h * (y + a.patterns_y * phase + a.patterns_y * a.phases * z)
                        frame = ((layer * a.patterns_z + z) * a.patterns_y + y) * a.patterns_x + x
                        target = a.output / str(phase) / f"{frame}.png"
                        target.parent.mkdir(parents=True, exist_ok=True)
                        if target.exists():
                            raise FileExistsError(target)
                        image = sheet.crop((left, top, left + w, top + h))
                        if a.templates:
                            image = image.resize((w * 2, h * 2), Image.Resampling.NEAREST)
                        image.save(target)

if __name__ == "__main__":
    main()
