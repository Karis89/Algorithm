"""一条命令完成图像转换、C++ 求解、独立评分及回放。"""
import argparse
from datetime import datetime
from pathlib import Path
import subprocess

from build_first import BIN, EXE, ROOT, build, needs_build
from prepare_image import prepare
from visualize import create_replay, read


def export_pieces(folder, rows, cols, side):
    # 仅从乱序图导出，文件名是乱序编号，不包含原位置。
    from PIL import Image
    target = folder / "pieces"
    target.mkdir()
    with Image.open(folder / "shuffled.png") as shuffled:
        for i in range(rows * cols):
            x, y = i % cols * side, i // cols * side
            shuffled.crop((x, y, x + side, y + side)).save(target / f"{i:04}.png")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", nargs="?", type=Path, default=ROOT / "data/samples/six.ppm")
    parser.add_argument("--rows", type=int, default=2)
    parser.add_argument("--cols", type=int, default=3)
    parser.add_argument("--crop", action="store_true", help="允许居中裁边，不拉伸、不修改原文件")
    parser.add_argument("--pieces", action="store_true", help="另存每一块为独立 PNG")
    parser.add_argument("--shuffle-seed", type=int, default=17)
    parser.add_argument("--matcher", choices=["ssd", "gradient", "fusion"], default="fusion")
    parser.add_argument("--solver", choices=["exhaustive", "greedy", "multi-greedy", "graph", "region-ga"])
    parser.add_argument("--rotate", action="store_true", help="每块独立随机旋转 0、90、180 或 270 度")
    parser.add_argument("--rotation-seed", type=int)
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--init", choices=["random", "mixed", "greedy-mixed"])
    parser.add_argument("--local-search", type=int, choices=[0, 1])
    parser.add_argument("--exe", type=Path, help="可指定已有的 CMake 构建产物")
    args = parser.parse_args()
    n = args.rows * args.cols
    solver = args.solver or ("region-ga" if args.rotate else
                             ("exhaustive" if n <= 9 else "multi-greedy"))
    if args.rotate and solver == "exhaustive":
        parser.error("旋转模式不支持穷举，请使用 region-ga、graph 或贪心。")
    if not args.rotate and args.init == "greedy-mixed":
        parser.error("--init greedy-mixed 仅适用于旋转模式")
    if not args.rotate and args.rotation_seed is not None:
        parser.error("--rotation-seed 需要 --rotate")
    if solver != "region-ga" and (args.init is not None or args.local_search is not None):
        parser.error("--init 和 --local-search 只适用于 region-ga")
    if solver == "exhaustive" and n > 9:
        parser.error("穷举最多支持 9 块，请改用 --solver multi-greedy。")
    if not 0 <= args.shuffle_seed <= 2147483647:
        parser.error("打乱种子范围为 0 到 2147483647。")

    # 只向 C++ 传项目内的 ASCII 相对路径，兼容含中文、空格的照片文件名。
    run = Path("results") / datetime.now().strftime("basic-%Y%m%d-%H%M%S-%f")
    source, out = run / "input.ppm", run / "output"
    try:
        (width, height), box = prepare(args.image, ROOT / source, (args.rows, args.cols), args.crop)
    except ImportError:
        parser.error("请先运行 python -m pip install Pillow")
    except (ValueError, OSError) as error:
        parser.error(str(error))
    x, y, right, bottom = box
    info = (f"{args.image.name}  {width}×{height}  取图范围 {box}  "
            f"输入 {right-x}×{bottom-y}  {args.rows} 行 {args.cols} 列  "
            f"边长 {(right-x)//args.cols} 像素")
    (ROOT / run / "input.txt").write_text(info + "\n", encoding="utf-8")
    print(info, flush=True)
    program = args.exe.resolve() if args.exe else ROOT / BIN / EXE
    if not args.exe and needs_build():
        build()
    if not program.is_file():
        parser.error(f"找不到程序 {program}")
    cmd = [program, "--image", source, "--rows", str(args.rows), "--cols", str(args.cols),
           "--shuffle-seed", str(args.shuffle_seed), "--matcher", args.matcher,
           "--solver", solver, "--seed", str(args.seed), "--out", out]
    if args.rotate:
        cmd.append("--rotate")
    for key in ("rotation_seed", "init", "local_search"):
        value = getattr(args, key)
        if value is not None:
            cmd.extend(["--" + key.replace("_", "-"), str(value)])
    subprocess.run(cmd, cwd=ROOT, check=True)
    folder = ROOT / out
    replay = create_replay(folder)
    metrics, = read(folder, "metrics.csv")
    if args.pieces:
        export_pieces(folder, args.rows, args.cols, int(metrics["piece_size"]))
    print(f"{args.matcher} + {solver}  位置准确率 {float(metrics['position_acc']):.1%}  "
          f"邻接准确率 {float(metrics['neighbor_acc']):.1%}")
    if metrics["timed_out"] == "1":
        print("已达到搜索时间限制，展示目前找到的最佳完整布局。")
    if args.rotate:
        print(f"朝向准确率 {float(metrics['orientation_acc']):.1%}  "
              f"位置与朝向全对 {float(metrics['complete_acc']):.1%}  "
              f"评分对齐角度 {metrics['alignment_deg']}°")
    print("用浏览器打开", replay)


if __name__ == "__main__":
    main()
