# 实验数据与报告用图

建议正文先用 [B 与 B+C 成对数据](pairs.csv)讨论初拼和全局优化，再用[按组统计](overview.csv)分析运行时间和稳定性。保留 111 次实图运行和 26 次模拟运行，均正常退出且没有超时。它们覆盖不同配置，不能合并为一个总准确率。复跑、调试和选图过程中重复的记录未计入。

## 旋转拼图的主要结果

B 使用图合并，B+C 使用包含图合并解、贪心解和随机个体的初始种群，运行区域遗传搜索并开启局部优化。两者都使用同一套边缘匹配。对每张图固定打乱种子 17、求解器种子 42，仅改变旋转种子 29–33。每一对的打乱图逐字节一致，B 的输出编号和朝向均与 B+C 第 0 代最优个体相同。

| 图像 | 方法 | 平均邻接准确率 | 平均位置与朝向同时正确率 | 整图完整还原 | 平均搜索时间 |
|---|---|---:|---:|---:|---:|
| 城市 10×10 | B | 100% | 100% | 5/5 | 3.34 ms |
| 城市 10×10 | B+C | 100% | 100% | 5/5 | 584.45 ms |
| 砖石墙 20×20 | B | 71.32% | 0.75% | 0/5 | 64.42 ms |
| 砖石墙 20×20 | B+C | 78.03% | 47.40% | 0/5 | 2775.40 ms |

![砖石墙五个旋转种子的逐次比较](wall-comparison.svg)

砖石墙的五次联合求解分别拼对 0、317、312、319、0 块。**47.40% 指平均有多少块的位置与朝向都对，五次均未还原整张图。** 五次的正确接缝数均增加，平均邻接准确率提高 6.71 个百分点。城市图上 B 已经完整还原，继续演化增加了耗时。样本为演示时选取的两张图，网格规模也不同，这组实验无法单独分离纹理和规模的影响。

## 数据索引

| 批次 | 次数 | 用途和控制条件 |
|---|---:|---|
| [rotation-graph](rotation-graph/summary.csv) | 20 | 主实验。两张图 × 5 个旋转种子 × 两种方法。奇数编号是 B，紧随的偶数编号是 B+C。 |
| [rotation](rotation/summary.csv) | 13 | 补充对照。0001 是固定方向城市，0002–0003 是旋转贪心，0004–0008 是城市随机初始化，0009–0013 是砖石墙贪心混合初始化。 |
| [fixed-textures](fixed-textures/summary.csv) | 54 | 9 张固定方向图片 × 10×10 和 20×20 × 多起点贪心、图合并、区域 GA。每张图两种规模共用相同裁剪，碎片边长随规模变化。 |
| [fixed-scenes](fixed-scenes/summary.csv) | 24 | 固定方向城市和风景 10×10，变异率为 0。每图两种基准各一次，普通 GA 与区域 GA 各 5 个求解器种子。 |
| [fixture](fixture/summary.csv) | 26 | 单独的 5×5 hard 人工代价表。比较普通 GA、区域交叉、混合初始化和局部搜索，见[消融说明](../../docs/genetic.md)。不能用于估计实图表现。 |

这些表整理自各批次原始运行目录。旋转主实验与补充对照对应 `a449356` 的程序。固定方向和模拟数据是先前实验的存档，具体条件见各批次配置。没有把不同版本的重复实测当作新样本。

## 如何取数

- [overview.csv](overview.csv) 按批次、输入、旋转开关、网格、算法、初始化方式与局部搜索分组。每次运行等权，`_mean` 是算术平均，`_sd` 是样本标准差。只有一次运行或该指标不适用时相应单元格留空。合并表格时以“批次 + run”定位，编号只在批次内唯一。
- 各批次的 `config.json` 记录实际运行配置，`summary.csv` 合并每次运行的指标与退出码，`layout.csv` 逐格保留求解器输出及评分真值，单位为度的角度按顺时针计算。汇总表中的 `image` 是运行时的相对路径，[inputs.csv](inputs.csv) 对应仓库内原图、裁剪左上角、尺寸和 SHA-256。原图来源见[数据说明](../../data/datasets.md)。
- `convergence.csv` 按 run、generation 记录 GA 每代耗时、最优代价、平均代价、最优布局和实际评价数量。第 0 代为初始种群，`elapsed_ms` 为累计搜索时间。图合并和贪心没有迭代曲线。[assembly.csv](rotation-graph/assembly.csv) 记录图合并过程中的最大区域快照，空格用 -1 表示。
- 准确率字段取 0 到 1。`position_acc` 按位置，`orientation_acc` 按编号核对朝向，`complete_acc` 要求两者同时正确，`exact` 表示整图完整还原。旋转实验允许整图转向等价，`alignment_deg` 是评分对齐角度。旋转模式的 `neighbor_acc` 按相接物理边对计，固定方向模式按有向邻接计。两版预测公式也有区别，不能直接比较总代价。
- 旋转实验在 Windows、MinGW GCC 15.2、CMake Release 下运行，融合权重 0.5，种群 40、50 代、变异率 0.05、搜索时限 5 秒。`prep_ms` 是代价预计算时间，`search_ms` 包含求解器初始化及搜索，均不含读图、独立评分或写盘。没有实测峰值内存。固定机器的一次计时不代表跨机器性能。

## 复现

在仓库根目录按[旋转实验步骤](../../docs/rotation.md)构建 Release、准备两个 PPM 输入。可直接把存档的配置交给批处理。每次使用新的输出目录。

```powershell
python experiments/run_experiments.py --exe build/release/bin/JigsawSolver.exe --config report/data/rotation-graph/config.json --out results/repeat-graph
python experiments/visualize.py results/repeat-graph/run-0012
python experiments/plot_results.py results/repeat-graph/run-0012
```

固定方向的两批实验使用以下 PowerShell 命令准备输入。需安装 Pillow。9 张纹理图统一按 20×20 居中裁剪，尺寸也能整除 10。准备完成后，将上方配置路径换成相应批次的 `config.json`，并换一个输出目录。模拟实验不需要图片。

```powershell
Import-Csv report/data/inputs.csv | ForEach-Object {
    if ($_.image -like 'results/repetition/*') {
        python experiments/prepare_image.py $_.source $_.image --grid 20 --crop
    } elseif ($_.image -like 'results/updated-city-scenery/*') {
        python experiments/prepare_image.py $_.source $_.image --grid 10 --crop
    }
}
```

已有 PPM 可复用，转换脚本拒绝覆盖文件。不同 JPEG 解码器、C++ 标准库和硬件可能造成像素、随机序列或计时差异。跨环境核对时先比较输入哈希、配置及布局。
