"""Convert to RGB PPM, with optional explicit centre cropping to a square-tile grid."""
import argparse
from pathlib import Path


def prepare(image, output, grid=None, crop=False):
    from PIL import Image
    with Image.open(image) as src:
        width, height = src.size
        box = (0, 0, width, height)
        if grid is not None:
            rows, cols = grid
            if rows < 1 or cols < 1 or rows * cols > 4096:
                raise ValueError("网格应包含 1 至 4096 块。")
            side = min(width // cols, height // rows)
            w, h = cols * side, rows * side
            if side < 2:
                raise ValueError("每块边长至少需要 2 像素，请减少行列数。")
            if (width, height) != (w, h) and not crop:
                raise ValueError(f"原图 {width}×{height} 无法完整切成 {rows} 行 {cols} 列的等大正方形。"
                                 f"请调整行列数，或加 --crop 同意居中裁成 {w}×{h}。")
            if max(w, h) > 16384 or w * h > 16777216:
                raise ValueError("图片过大。请选用单边不超过 16384、总像素不超过 16777216 的图片。")
            x, y = (width - w) // 2, (height - h) // 2
            box = (x, y, x + w, y + h)
        output.parent.mkdir(parents=True, exist_ok=True)
        with output.open("xb") as out:
            src.crop(box).convert("RGB").save(out, format="PPM")
        return src.size, box


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("image", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    prepare(args.image, args.output)


if __name__ == "__main__":
    main()
