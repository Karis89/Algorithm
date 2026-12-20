"""Convert the solver's binary PPMs to PNG and create a local replay, without pip."""
import argparse
import base64
import csv
import json
import struct
import zlib
from pathlib import Path


def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))


def png(path):
    # Only accepts the P6 format produced by write_ppm, not arbitrary input files.
    magic, shape, maxval, rgb = path.read_bytes().split(b"\n", 3)
    w, h = map(int, shape.split())
    if magic != b"P6" or maxval != b"255" or len(rgb) != w*h*3:
        raise ValueError("expected JigsawSolver P6 output")
    rows = b"".join(b"\0" + rgb[y*w*3:(y+1)*w*3] for y in range(h))
    data = (b"\x89PNG\r\n\x1a\n" +
            chunk(b"IHDR", struct.pack(">2I5B", w, h, 8, 2, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))
    path.with_suffix(".png").write_bytes(data)
    return base64.b64encode(data).decode("ascii")


def read(folder, name):
    with (folder / name).open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path)
    folder = parser.parse_args().folder
    metrics, = read(folder, "metrics.csv")
    original = png(folder / "shuffled.ppm")
    png(folder / "result.ppm")
    rows, cols = int(metrics["rows"]), int(metrics["cols"])
    frames = [["打乱后", list(range(rows * cols))]]
    for frame in read(folder, "convergence.csv"):
        frames.append([f"第 {int(frame['generation'])} 代", list(map(int, frame["layout"].split()))])
    layout = read(folder, "layout.csv")
    frames.append(["最终输出", [int(x["piece_id"]) for x in layout]])
    frames.append(["原图对照（仅评分）", [int(x["truth_id"]) for x in layout]])
    message = {"demo": "演示模式 · 仅保留输入顺序", "fixture": "模拟代价 · 仅供调试",
               "image": "图像输入 · 查看逐代最优布局"}[metrics["mode"]]
    page = TEMPLATE.replace("@NOTE@", message).replace("@PIXELS@", original)
    page = page.replace("@CONFIG@", json.dumps([rows, cols, frames], ensure_ascii=False))
    target = folder / "replay.html"
    target.write_text(page, encoding="utf-8")
    print(target)


TEMPLATE = """<!doctype html><html lang="zh-CN"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>拼图还原 · 布局回放</title>
<style>
body{margin:5vh auto;max-width:800px;padding:0 20px;background:#f3f6f6;color:#142f42;
font:16px system-ui,"Microsoft YaHei",sans-serif}small{color:#006c69;letter-spacing:2px}
h1{font-size:1.7rem}section{display:flex;gap:24px;flex-wrap:wrap}figure{flex:1 1 260px;margin:0}
canvas{display:block;width:100%;image-rendering:pixelated;background:#fff}
figcaption{padding:10px 0}input{accent-color:#006c69;width:100%;margin:24px 0}
button{padding:8px 18px;background:#006c69;border:0;border-radius:5px;color:white;cursor:pointer}
button:disabled{opacity:.45}footer{display:flex;justify-content:space-between;align-items:center}
</style>
<small>JIGSAW / 布局回放</small><h1>@NOTE@</h1>
<section><figure><canvas id="input"></canvas><figcaption>输入布局</figcaption></figure>
<figure><canvas id="output"></canvas><figcaption id="label"></figcaption></figure></section>
<input id="time" type="range" aria-label="回放帧" min="0">
<footer><button id="back">上一帧</button><span id="index"></span><button id="forward">下一帧</button></footer>
<script>
const [rows,cols,frames]=@CONFIG@;
const el=id=>document.getElementById(id), pic=new Image(), bar=el('time');
function draw(id, layout) {
  const canvas=el(id), ctx=canvas.getContext('2d'), s=pic.width/cols;
  canvas.width=pic.width; canvas.height=pic.height;
  layout.forEach((p,i)=>ctx.drawImage(pic,p%cols*s,Math.floor(p/cols)*s,s,s,
        i%cols*s,Math.floor(i/cols)*s,s,s));
}
function update() {
  const i=Number(bar.value);
  draw('output',frames[i][1]);
  el('label').textContent=frames[i][0]; el('index').textContent=(i+1)+' / '+frames.length;
  el('back').disabled=i===0; el('forward').disabled=i===frames.length-1;
}
pic.onload=()=>{
  bar.max=frames.length-1; bar.value=frames.length-2; bar.oninput=update;
  el('back').onclick=()=>{bar.stepDown();update()};
  el('forward').onclick=()=>{bar.stepUp();update()};
  draw('input',frames[0][1]); update();
};
pic.src='data:image/png;base64,@PIXELS@';
</script></html>"""

if __name__ == "__main__":
    main()
