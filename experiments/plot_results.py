"""Draw the two GA curves as SVG using only the standard library."""
import argparse
import csv
import math
from html import escape
from pathlib import Path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("folder", type=Path)
    folder = ap.parse_args().folder
    with (folder / "convergence.csv").open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f))
    if not rows:
        raise SystemExit("No history. Demo and single-pass solvers have no GA curve.")
    with (folder / "metrics.csv").open(encoding="utf-8", newline="") as f:
        info = next(csv.DictReader(f))
    title = escape(f"{info['solver']} / {info['mode']} / seed {info['seed']}")
    times = [float(r["elapsed_ms"]) for r in rows]
    series = [[float(r[key]) for r in rows] for key in ("best_cost", "mean_cost")]
    values = series[0] + series[1]
    if not all(math.isfinite(v) and v >= 0 for v in times + values):
        raise ValueError("Expected finite nonnegative time and cost")
    end = max(times) or 1
    low, high = min(values), max(values)
    if low == high:
        low, high = max(0, low - 1), high + 1

    svg = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 820 420" '
           'font-family="sans-serif" font-size="14" fill="#142f42">',
           '<rect width="820" height="420" fill="white"/>',
           f'<text x="92" y="32" font-size="20">{title}</text>',
           '<text x="18" y="56">Cost</text>',
           '<text x="410" y="410" text-anchor="middle">Search time (ms)</text>']
    for i in range(6):
        x, y = 110 + 134 * i, 350 - 55 * i
        svg.extend([
            f'<path d="M110 {y}H780" stroke="#d4e0df"/>',
            f'<text x="100" y="{y+5}" text-anchor="end">{low+(high-low)*i/5:.5g}</text>',
            f'<text x="{x}" y="378" text-anchor="middle">{end*i/5:.4g}</text>'])
    for k, (label, color) in enumerate((("Best", "#006c69"), ("Mean", "#b44428"))):
        points = [(110+670*t/end, 350-275*(v-low)/(high-low)) for t, v in zip(times, series[k])]
        coords = " ".join(f"{x:.2f},{y:.2f}" for x, y in points)
        svg.append(f'<text x="{630+75*k}" y="32" fill="{color}">{label}</text>')
        svg.append(f'<polyline fill="none" stroke="{color}" stroke-width="2" points="{coords}"/>')
        if len(points) == 1:
            x, y = points[0]
            svg.append(f'<circle cx="{x}" cy="{y}" r="3" fill="{color}"/>')
    svg.append("</svg>")
    (folder / "convergence.svg").write_text("\n".join(svg), encoding="utf-8")


if __name__ == "__main__":
    main()
