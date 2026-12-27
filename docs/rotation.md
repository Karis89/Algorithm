# 旋转拼图

把等大的正方形碎片打乱，每块再独立随机旋转 0°、90°、180° 或 270°。已知行列数，无缺块、翻面或任意角度旋转。求解器从接缝判断每块放在哪里、朝向哪里。输入原图仅用于生成问题与事后核对。

## 两张图怎么演示

在仓库根目录执行。需要 Python、Pillow 和支持 C++17 的 g++。如已构建 CMake Release，可在每行后加 `--exe build/release/bin/JigsawSolver.exe`。

```powershell
python experiments/first.py data/datasets/repetition/city.jpg --rows 10 --cols 10 --crop --rotate
python experiments/first.py data/datasets/repetition/patterned_brick_wall_02.jpg --rows 20 --cols 20 --crop --rotate --init mixed --local-search 1
```

- **城市图讲方法。** 打开第一条命令打印的 replay.html，点“从头看”，接着看第 0、1、2 代。按各帧的最佳整图角度单独核对，本次位置与朝向均正确的块数依次为 1、87、100。点“最终输出”可看到城市横了过来，再点“评分对齐”。只看接缝无法区分整幅图哪边朝上。
- **砖石墙讲局限。** 第二张图有很多相似的水平砖缝。本次 760 条接缝拼对了 553 条，但整图对齐后只有 3 块位置正确，这 3 块的方向都错了。点击“对照原图”比较纹理细节。局部连续不保证整幅图排对。

两次都用打乱种子 17、旋转种子 29、算法种子 42。上面是本机 Release 的单次记录，换种子或标准库可能得到不同布局。HTML 自带图片和各帧数据，可离线单独打开。打乱图、原始输出、评分对齐图分别为 shuffled.png、result.png、aligned.png。

## 从判断邻居到全局优化

1. **描述一块拼图。** 每个位置记录乱序编号和从输入状态顺时针转过的次数 `(id, r)`，同一编号只能用一次。物理边按上、右、下、左编号 0 到 3。顺时针转一次，原来的上边变成右边。于是朝棋盘方向 `d` 的物理边是 `4*id + (d+4-r)%4`。只保存四条边，不必为每种朝向复制图像。
2. **比较两条物理边。** 沿每块外框顺时针提取像素，比较时把其中一条边反序。设跨缝的四个像素依次为 `u v | w z`，对每个位置、每个 RGB 通道累加下式。双向平均让左右交换或整图旋转后的代价一致。

   ```text
   (1-λ)·(v-w)² + λ·[(2v-u-w)² + (2w-z-v)²]/2
   ```

   `ssd` 取 λ=0，`gradient` 取 λ=1，默认 `fusion` 取 λ=0.5。总分只累加每格右侧和下侧的接缝，越小越好。固定方向版为单向预测，两版总分不宜直接比较。
3. **生成候选解。** `greedy` 固定左上角为 0 号，试 4 个朝向，按行选择与左、上邻居总代价最低的剩余块和朝向。`multi-greedy` 尝试全部 4N 个起点，受时间预算限制。`region-ga` 默认随机初始化。`--init mixed` 另用不同起点的贪心解填约五分之一种群，初始化中的贪心最多使用约四分之一搜索时间。固定方向的图合并、穷举和普通 GA 未接入旋转模式。
4. **遗传搜索。** 锦标赛选父代，保留精英。子代从一个种子向外长，优先接上两个父代都同意的物理边，其次选至少一方支持且互为最佳匹配的边。否则优先扩展匹配把握大的边，在该空格比较所有未用块的 4 个朝向，计入所有已放邻居。两个父代即使整图朝向不同，也能保留相同接缝。
5. **修正局部错误。** 触发变异时随机选择转一块、交换两块、交换并比较两块的 16 种朝向组合。`--local-search 1` 另做一轮单块转动，再从最多 3 个接缝损失较大的位置出发尝试交换，至多接受一次降分交换。增量计算只重算受影响的接缝，两块相邻时公共接缝算一次。

实现入口见 [物理边代价](../src/rotation/edge_matrix.cpp)、[遗传搜索](../src/rotation/genetic.cpp)、[交叉](../src/rotation/crossover.cpp)、[变异和优化](../src/rotation/operators.cpp)、[独立评分](../src/rotation/metrics.cpp)和[测试](../tests/test_rotation.cpp)。

## 复杂度

N 为碎片数，L 为每块边长，M 为种群大小，G 为迭代代数。不计读写，默认限制每次搜索 5 秒，代价预计算另计。直接枚举有 N! × 4ᴺ 种带朝向布局。下表为实际使用的启发式方法，不保证全局最优。

| 步骤 | 时间 | 依据 |
|---|---|---|
| 预计算 | O(N²L) | 4N 条物理边两两比较，每次扫描 L 个像素 |
| 单起点 / 多起点贪心 | O(N²) / O(N³) | 逐格扫描剩余块，多起点再枚举起始块 |
| 单次区域交叉 | O(N²) | 每放一块最多扫描 O(N) 条边界和候选 |
| 单次局部优化 | O(N) | 固定 3 个可疑位置、16 种角度组合，每次试探最多检查 8 条缝 |
| 区域遗传搜索 | O((G+1)MN²) | 含初始化，演化部分为 O(GMN²) |

代价矩阵只保存下三角，含对角共 `4N(4N+1)/2` 个 double。400 块约 9.77 MiB，4096 块约 1 GiB。另有种群 O(MN)、逐代快照 O(GN) 和像素 O(NL²)。

## 如何评分

整图转动不改变接缝。方形网格尝试 4 个整图方向，长方形保持行列数，只尝试 0° 和 180°。先选位置与朝向同时正确数最多的方向，并列时依次优先位置正确数、朝向正确数、较小转角。同一个角度用于所有对齐指标。求解器不读真值，评分也不会改写原始解。

| 字段 | 含义 |
|---|---|
| alignment_deg | 从原始输出顺时针转到评分方向的度数 |
| position_acc | 编号处在正确位置的比例 |
| orientation_acc | 按编号核对朝向的比例，不要求处在正确位置 |
| complete_acc / exact | 位置与朝向同时正确的块占比 / 是否所有块均正确 |
| neighbor_acc | 原图中仍然相接的无向物理边对占比，分母为 2N−行数−列数，单块约定为 1 |

## 复现实验

在仓库根目录运行，输入文件和结果目录应为新路径。重复运行时已备好的 PPM 可以直接复用，给批处理换一个 `--out` 目录即可。

```powershell
cmake --preset release
cmake --build --preset release -j 6
ctest --preset release
python experiments/prepare_image.py data/datasets/repetition/city.jpg results/rotation-input/city.ppm --grid 10 --crop
python experiments/prepare_image.py data/datasets/repetition/patterned_brick_wall_02.jpg results/rotation-input/wall.ppm --grid 20 --crop
python experiments/run_experiments.py --exe build/release/bin/JigsawSolver.exe --config experiments/configs/rotation.json --out results/rotation-demo
python experiments/visualize.py results/rotation-demo/run-0004
python experiments/visualize.py results/rotation-demo/run-0009
```

[批处理配置](../experiments/configs/rotation.json)共 13 次。城市取中心 680×680，砖石墙取中心 1020×1020。固定打乱种子 17 和算法种子 42，区域 GA 使用种群 40、50 代、变异率 0.05。第 1 次为固定方向城市对照，第 2、3 次为城市旋转贪心和多起点贪心，旋转种子 29，分别拼对 36/180、101/180 条缝。后 10 次只在各图组内改变旋转种子。下表是本机 Release 的实测结果，均未超时。

| 旋转种子 | 城市完整正确块数 / 100 | 砖石墙完整正确块数 / 400 | 砖石墙正确接缝 / 760 |
|---|---:|---:|---:|
| 29 | 100 | 0 | 553 |
| 30 | 100 | 0 | 555 |
| 31 | 100 | 317 | 587 |
| 32 | 100 | 297 | 559 |
| 33 | 100 | 319 | 586 |

城市用随机初始化，关局部搜索，5 次均在第 2 代首次完全还原。砖石墙用混合初始化，开局部搜索。两组图像内容、碎片规模和参数均不同，只用于演示，不用于归因或估计对新图的成功率。
