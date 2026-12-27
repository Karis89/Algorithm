# JigsawSolver · 智能拼图还原

**第一版已支持等大正方形、方向固定、无缺块的拼图。** 已实现从像素计算接缝代价、小图穷举、单起点和多起点贪心。同时支持图合并、普通 GA、区域交叉、混合初始化与定向局部搜索。请勿把 demo 或模拟代价作为图像实验结果。

**制作 PPT**　[旋转版对照图、回放与收敛曲线](demo/README.md) · [固定方向版选图及来源](data/datasets.md) · [全部 12 张原图](data/datasets/repetition/)

**写报告**　[实验说明与统计口径](report/data/README.md) · [每组均值和标准差](report/data/overview.csv) · [B 与 B+C 成对结果](report/data/pairs.csv) · [砖石墙对比图](report/data/wall-comparison.svg)

### 旋转扩展

加 `--rotate` 后，每块独立随机旋转 0°、90°、180° 或 270°，默认用融合匹配和区域遗传算法同时恢复位置和朝向。安装 Pillow 后可直接试城市图。

```powershell
python experiments/first.py data/datasets/repetition/city.jpg --rows 10 --cols 10 --crop --rotate
# B 单独进行图合并，可在回放中观察最大区域的变化
python experiments/first.py data/datasets/repetition/city.jpg --rows 10 --cols 10 --crop --rotate --solver graph
# B 图合并和贪心提供种子，C 做区域遗传搜索与局部优化
python experiments/first.py data/datasets/repetition/patterned_brick_wall_02.jpg --rows 20 --cols 20 --crop --rotate --solver region-ga --init mixed --local-search 1
```

打开程序打印的 HTML，点击“从头看”观察每代结果。“最终输出”保留求解器的原始朝向，“评分对齐”只将整图转到参考方向。详见[旋转算法、复杂度和两张演示图实测](docs/rotation.md)。省略 `--rotate` 仍走固定方向流程。

### 先看第一版

在本目录打开 PowerShell，按 [中文分步教程](docs/第一版上手.md) 操作。本机可直接运行下面的第一条命令。第二条用于替换成自己的照片。

```powershell
python experiments/first.py --pieces
python experiments/first.py "照片.jpg" --rows 5 --cols 4 --crop --pieces
```

程序会打印 HTML 回放的完整路径。`--crop` 允许居中裁边，省略它就要求完整保留原图范围。`--pieces` 另存乱序方块。Python 入口需要 Pillow，C++ 核心不依赖第三方图像库。用 `python experiments/build_first.py --test` 重新编译并验证基础版，输出到 `build/basic`。保留了原来的 CMake 路线，旧的 `build/dev` 缓存来自另一台机器。

| 我负责 | 从这里动手 | 第一项可以检查的结果 |
|---|---|---|
| A · 边缘匹配 | [matcher.cpp](src/matching/matcher.cpp) · [测试](tests/test_matching.cpp) | 对 six.ppm，原排列 RGB 平方误差总和应为 13650 |
| B · 基准求解和验证 | [baseline.cpp](src/baseline/baseline.cpp) · [测试](tests/test_baseline.cpp) | 枚举 720 种排列，easy 模拟矩阵的最小代价应为 7 |
| C · 遗传搜索 | [genetic_solver.cpp](src/genetic/genetic_solver.cpp) · [测试](tests/test_genetic.cpp) | 每代都是合法排列，历史最优代价不增加 |

## 使用 CMake 验证项目骨架

在含有本文件的目录打开 PowerShell。预设需要 CMake 3.21+、Ninja 和支持 C++17 的编译器（如 MinGW-w64 GCC）。不需要联网下载 C++ 库。Python 3.9+ 仅供辅助实验。

```powershell
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
./build/dev/bin/JigsawSolver.exe --help
./build/dev/bin/JigsawSolver.exe --fixture easy --solver demo --out results/first
python experiments/visualize.py results/first
```

用浏览器打开 `results/first/replay.html`。初始输出和打乱图相同，拖到最后一帧才显示参考原图。程序拒绝覆盖已有结果，重跑请用新目录，例如 `--out results/second`。Linux/macOS 去掉 .exe。若 MinGW 的程序找不到运行库，检查编译器 bin 目录是否在 PATH 中。

CTest 有 7 组。core、evaluation、matching、baseline、genetic、rotation 和 smoke 均应通过，无跳过项。

### 各组独立开发

只需配置一次。之后选取自己对应的命令执行，其他组的算法不参与链接。

```powershell
cmake --build --preset dev --target test_matching
ctest --preset dev -R "^matching$" -V

cmake --build --preset dev --target test_baseline
ctest --preset dev -R "^baseline$" -V

cmake --build --preset dev --target test_genetic
ctest --preset dev -R "^genetic$" -V
```

B、C 可以直接在测试中调用 `make_sample` 和 `fixture_costs`。A 只需读入六块样图。每个模块新增 .cpp 后记得登记到自己的 CMakeLists.txt。联调主程序前重新构建整个项目，避免误跑旧的可执行文件。

### Visual Studio 或其他生成器

安装 Visual Studio 的 C++ 桌面开发组件。在开发者终端中可使用以下命令，无需 Ninja。CLion、VS Code 也可直接打开本目录。不要让两个生成器共用一个构建目录。

```powershell
cmake -S . -B build/vs -G "Visual Studio 17 2022"
cmake --build build/vs --config Debug
ctest --test-dir build/vs -C Debug --output-on-failure
./build/vs/bin/Debug/JigsawSolver.exe --out results/vs-first
```

## 使用图像求解或模拟矩阵

命令行默认 2 行 3 列。用 `--grid 10` 设置正方形，或用 `--rows 2 --cols 3`。使用 `--fixture` 时采用模拟代价。用 `--image` 读图时记得明确选择求解器，直接运行 C++ 的默认 demo 只保留乱序。

```powershell
# B 用模拟矩阵独立检查图合并与贪心。20 × 20 的 easy 应得到总代价 760，exact=1。
./build/dev/bin/JigsawSolver.exe --fixture easy --grid 20 --solver graph --out results/b-graph
./build/dev/bin/JigsawSolver.exe --fixture easy --solver greedy --out results/b1
# C 普通交叉和区域交叉可独立运行，混合初始化由主程序调用 B
./build/dev/bin/JigsawSolver.exe --fixture hard --grid 5 --solver ga --seed 23 --out results/c1
./build/dev/bin/JigsawSolver.exe --fixture hard --grid 5 --solver region-ga --init mixed --local-search 1 --seed 11 --mutation 0 --out results/c2
python experiments/visualize.py results/c2
python experiments/plot_results.py results/c2
# 用六块算例验证图像求解
./build/dev/bin/JigsawSolver.exe --image data/samples/six.ppm --matcher fusion --lambda 0.5 --solver exhaustive --out results/ab1
```

目前选择未完成算法时，程序明确报告 Not implemented，返回 3，不生成假结果。返回 1 表示参数、文件、校验等其他错误。正常返回 0。

## 批量实验

C 模块的[算法、运行示例与验证记录](docs/genetic.md)列出了各组参数。使用 `--config experiments/configs/genetic.json` 可跑 26 次模拟对照，无需图像匹配器。

```powershell
cmake --preset release
cmake --build --preset release
ctest --preset release
python experiments/run_experiments.py --exe build/release/bin/JigsawSolver.exe --out results/batch-01
python experiments/visualize.py results/batch-01/run-0001
```

默认 [demo.json](experiments/configs/demo.json) 运行四组模拟代价。`experiments/configs/comparison.json` 可用于六块图像上的贪心和遗传算法对照。批处理保存配置、每次运行日志、status.csv 和汇总表 summary.csv。若有任务失败，脚本最终返回非零，失败项只在状态表中记录，正式报告须单独统计。不要只保留成功样本。

- `python experiments/plot_results.py 运行目录` 用已有的 GA 历史生成 convergence.svg。demo 没有迭代，脚本会说明原因。
- `python experiments/visualize.py 运行目录` 生成打乱图、输出图和独立 HTML 回放。旋转模式还会导出 aligned.png。回放读取布局记录，不重新跑算法。
- 可选 PNG/JPEG 转换需要 Pillow。装好后运行 `python experiments/prepare_image.py photo.png data/datasets/photo.ppm`。转换不会自动裁剪，原图长宽必须对应指定网格与方块尺寸。
- 不要用 Debug 比性能。统一 Release、机器、线程、图像与随机种子，正式实验仅纳入 mode=image 并核查状态表。

## 小组资料

[接口规则和数据流](docs/interfaces.md) · [Git 协作与任务顺序](docs/collaboration.md) · [贡献记录](docs/contributions.md) · [算法及代码出处](docs/references.md) · [报告提纲](report/README.md)
