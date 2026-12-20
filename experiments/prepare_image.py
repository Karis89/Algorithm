"""Optional file converter. Only changes the container/colour mode, never infers placement."""
import argparse
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("image", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    from PIL import Image
    with Image.open(args.image) as src:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with args.output.open("xb") as out:
            src.convert("RGB").save(out, format="PPM")


if __name__ == "__main__":
    main()
