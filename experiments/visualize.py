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
    print(create_replay(folder))


def create_replay(folder):
    metrics, = read(folder, "metrics.csv")
    shuffled = png(folder / "shuffled.ppm")
    png(folder / "result.ppm")
    rows, cols = int(metrics["rows"]), int(metrics["cols"])
    rotate = "alignment_deg" in metrics
    alignment = int(metrics.get("alignment_deg", 0))
    if rotate:
        png(folder / "aligned.ppm")
    frames = [["打乱后", list(range(rows * cols)), []]]
    if metrics["solver"] == "graph" and (folder / "assembly.csv").exists():
        for step in read(folder, "assembly.csv"):
            ids = list(map(int, step["layout"].split()))
            count = len(ids) - ids.count(-1)
            frames.append([f"基础合并 {int(step['merges'])} 次 · 最大区域 {count} 块",
                           ids, list(map(int, step["rotation_deg"].split())), "region"])
    for frame in read(folder, "convergence.csv"):
        frames.append([f"第 {int(frame['generation'])} 代", list(map(int, frame["layout"].split())),
                       list(map(int, frame.get("rotation_deg", "").split()))])
    layout = read(folder, "layout.csv")
    frames.append(["最终输出", [int(x["piece_id"]) for x in layout],
                   [int(x.get("rotation_deg", 0)) for x in layout]])
    frames.append(["原图对照（仅评分）", [int(x["truth_id"]) for x in layout],
                   [int(x.get("truth_rotation_deg", 0)) for x in layout]])
    solver = metrics["solver"]
    method = {"exhaustive": "穷举搜索", "greedy": "单起点贪心", "multi-greedy": "多起点贪心",
              "ga": "遗传算法", "region-ga": "区域遗传算法", "graph": "图合并"}.get(solver, "布局回放")
    matcher = {"ssd": "颜色差", "gradient": "梯度预测", "fusion": "颜色差与梯度预测"}.get(
        metrics["matcher"], "图像匹配")
    message = {"demo": "演示模式 · 仅保留输入顺序", "fixture": "模拟代价 · 仅供调试",
               "image": f"{matcher}  /  {method}"}[metrics["mode"]]
    status = ("已超时，显示当前最佳布局" if metrics["timed_out"] == "1" else
              "完整还原" if metrics["exact"] == "1" else "有错位")
    stats = (f"{rows} 行 × {cols} 列　每块 {int(metrics['piece_size'])} 像素见方　"
             f"位置准确率 {float(metrics['position_acc']):.1%}　"
             f"邻接准确率 {float(metrics['neighbor_acc']):.1%}　{status}")
    if rotate:
        message = "旋转拼图 · " + message
        stats += (f"<br>按整图旋转等价评分　朝向准确率 {float(metrics['orientation_acc']):.1%}　"
                  f"位置与朝向全对 {float(metrics['complete_acc']):.1%}　"
                  f"评分对齐角度 {alignment}°")
    greedy = solver in ("greedy", "multi-greedy") and len(frames) == 3
    page = TEMPLATE.replace("@NOTE@", message).replace("@STATS@", stats).replace("@PIXELS@", shuffled)
    page = page.replace("@CONFIG@", json.dumps([rows, cols, frames, greedy, rotate, alignment],
                                             ensure_ascii=False))
    target = folder / "replay.html"
    target.write_text(page, encoding="utf-8")
    return target


TEMPLATE = """<!doctype html><html lang="zh-CN"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>拼图还原 · 布局回放</title>
<style>
body{margin:4vh auto;max-width:900px;padding:0 20px 30px;background:#f6f7f4;color:#172c35;
font:16px/1.6 system-ui,"Microsoft YaHei",sans-serif}small{font-weight:700;color:#006c69;letter-spacing:2px}
h1{font-size:clamp(20px,4vw,28px);margin:4px 0}p{margin:5px 0 16px;color:#415761;font-size:15px}
section{display:flex;gap:20px;flex-wrap:wrap}figure{flex:1 1 260px;margin:0}
canvas{display:block;width:100%;background:#e0e6e4;border-radius:5px}
figcaption{font-weight:600;margin:6px 0}input{accent-color:#006c69}
#time{width:100%;margin:12px 0 16px}#hint{min-height:1.6em;margin:10px 0 2px}
button{padding:8px 15px;background:#006c69;border:0;border-radius:5px;color:white;cursor:pointer;
font:inherit;font-size:14px}button:disabled{opacity:.45}#truth,#result{background:#304a55}
footer,aside{display:flex;gap:10px;align-items:center;flex-wrap:wrap}
aside{justify-content:space-between;margin-top:14px}#index{margin-right:auto;font-variant-numeric:tabular-nums}
label{font-size:14px;cursor:pointer}#wrongLabel{color:#a82e27}
</style>
<small>JIGSAW　/　拼图还原</small><h1>@NOTE@</h1><p>@STATS@</p>
<section><figure><figcaption>打乱后的输入</figcaption><canvas id="input"></canvas></figure>
<figure><figcaption id="label"></figcaption><canvas id="output"></canvas></figure></section>
<aside><label><input id="ids" type="checkbox"> 显示乱序编号</label>
<label id="wrongLabel"><input id="wrong" type="checkbox"> 红框标出最终错位</label></aside>
<p id="hint" aria-live="polite"></p>
<input id="time" type="range" aria-label="回放帧" min="0">
<footer><button id="back">上一步</button><button id="forward">下一步</button>
<button id="start">从头看</button><span id="index"></span>
<button id="result">最终输出</button><button id="aligned" hidden>评分对齐</button>
<button id="truth">对照原图</button></footer>
<script>
const [rows,cols,frames,greedy,rotate,alignment]=@CONFIG@;
const el=id=>document.getElementById(id), pic=new Image(), bar=el('time');
const [,result,angles]=frames[frames.length-2], [,truth,truthAngles]=frames[frames.length-1];
const last=greedy ? rows*cols : frames.length-2;
// 将原始解整体转到评分坐标系。按碎片编号记错，原始输出和对齐图共用标记。
const aligned=[], turned=[], wrong=new Set();
result.forEach((p,i)=>{
  let x=i%cols, y=Math.floor(i/cols), w=cols, h=rows;
  for(let k=0;k<alignment;k+=90) [x,y,w,h]=[h-1-y,x,h,w];
  const j=y*cols+x;
  aligned[j]=p; turned[j]=(angles[i]+alignment)%360;
  if(p!==truth[j] || turned[j]!==truthAngles[j]) wrong.add(p);
});
function draw(id, layout, degrees=[], mark=false) {
  const canvas=el(id), ctx=canvas.getContext('2d'), src=pic.width/cols;
  const s=Math.max(1,Math.floor(1000/Math.max(rows,cols)));
  canvas.width=cols*s; canvas.height=rows*s;
  ctx.imageSmoothingEnabled=src>8;
  layout.forEach((p,i)=>{
    if(p<0) return;
    const x=i%cols*s, y=Math.floor(i/cols)*s;
    const angle=degrees[i]||0;
    ctx.save();
    ctx.translate(x+s/2,y+s/2);
    ctx.rotate(angle*Math.PI/180);
    ctx.drawImage(pic,p%cols*src,Math.floor(p/cols)*src,src,src,-s/2,-s/2,s,s);
    ctx.restore();
    if(el('ids').checked){
      ctx.lineWidth=1; ctx.strokeStyle='#ffffffae'; ctx.strokeRect(x,y,s,s);
      const tag=rotate ? p+'·'+angle+'°' : String(p);
      const f=Math.max(1,Math.min(30,Math.floor(s*(rotate ? .16 : .32))));
      ctx.font='bold '+f+'px sans-serif';
      ctx.fillStyle='#102832d9'; ctx.fillRect(x,y,ctx.measureText(tag).width+f*.7,f*1.35);
      ctx.fillStyle='white'; ctx.fillText(tag,x+f*.35,y+f);
    }
    if(mark && wrong.has(p)){
      const d=Math.min(7,s*.09);
      ctx.strokeStyle='#ff483c'; ctx.lineWidth=d; ctx.strokeRect(x+d/2,y+d/2,s-d,s-d);
    }
  });
}
let showAligned=false;
function update() {
  const i=Number(bar.value);
  let frame=frames[i], hint='编号按打乱后的顺序分配，求解器看不到原图。';
  if(i===last+1){
    frame=frames[frames.length-1];
    hint='这是评分用的参考排列。点击“最终输出”可返回算法的结果。';
  }else if(frame && frame[3]==='region'){
    hint='居中显示基础图合并时的最大区域。最终布局还会比较装箱和区域生长的结果。';
  }else if(greedy && i>0){
    const pos=i-1, sides=[];
    if(pos%cols) sides.push('左边的 '+result[pos-1]+' 号');
    if(pos>=cols) sides.push('上方的 '+result[pos-cols]+' 号');
    hint=pos===0 ? '回放最终选中的起点。先把 '+result[0]+' 号放在左上角。' :
      '第 '+i+' 步，与'+sides.join('、')+' 比较接缝，选出未用碎片中代价最低的 '+result[pos]+' 号。';
    frame=[i===last ? '最终输出' : '已放入 '+i+' / '+last+' 块',result.slice(0,i),angles.slice(0,i)];
  }
  if(rotate && i===last){
    if(showAligned) frame=['评分对齐图',aligned,turned];
    hint=showAligned ? '仅为评分，将整幅输出顺时针转 '+alignment+'°，没有单独移动碎片。' :
      '当前为算法原始输出。红框按整图对齐后的编号和朝向判断。';
  }else if(rotate && i!==last+1){
    hint+=' 角度表示相对输入碎片的顺时针转角。';
  }
  draw('output',frame[1],frame[2],i===last && el('wrong').checked);
  el('label').textContent=frame[0]; el('index').textContent=(i+1)+' / '+(last+2);
  el('hint').textContent=hint;
  el('back').disabled=i===0; el('forward').disabled=i===last+1;
  el('wrong').disabled=i!==last;
}
pic.onload=()=>{
  bar.max=last+1; bar.value=last; bar.oninput=()=>{showAligned=false;update()};
  el('back').onclick=()=>{bar.stepDown();bar.oninput()};
  el('forward').onclick=()=>{bar.stepUp();bar.oninput()};
  el('start').onclick=()=>{bar.value=0;bar.oninput()};
  el('truth').onclick=()=>{bar.value=last+1;update()};
  el('result').onclick=()=>{bar.value=last;bar.oninput()};
  el('aligned').hidden=!rotate;
  el('aligned').onclick=()=>{bar.value=last;showAligned=true;update()};
  el('ids').checked=pic.width/cols<=4;
  el('ids').onchange=()=>{draw('input',frames[0][1]);update()};
  el('wrong').onchange=update;
  draw('input',frames[0][1]); update();
};
pic.src='data:image/png;base64,@PIXELS@';
</script></html>"""

if __name__ == "__main__":
    main()
