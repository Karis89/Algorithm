# 开发接口与实验约定

## 旋转模式

`--rotate` 仅支持真实图像，使用独立的 [rotation 接口](../include/rotation/rotation_solver.h)。`scramble` 在打乱后旋转像素，`Placement{id,rotation}` 表示乱序编号和相对输入顺时针转动的次数。边序为上、右、下、左，对边用 `d ^ 2`，与固定方向的 Direction 枚举分开。求解器只收到 EdgeMatrix、配置及初始化选项。参考布局只供评分和回放。

旋转版 metrics.csv 追加 rotation_seed、orientation_acc、complete_acc、alignment_deg。layout.csv 追加 rotation_deg 和 truth_rotation_deg，分别对应同格的输出编号与参考编号。convergence.csv 追加与 layout 一一对应的 rotation_deg 序列。result.ppm 保留原始输出，aligned.ppm 仅用于对照。详见[旋转版说明](rotation.md)。

`--rotate --solver graph` 用同一个 EdgeMatrix 计算图合并解，额外生成 assembly.csv。merges 记录基础合并成功次数，layout 和 rotation_deg 是当时最大区域居中显示的快照，空位编号为 -1。装箱、生长和偏移校正可能改变初拼关系，最终结果以 layout.csv 为准。单行和单列跳过 2×2 验证。

旋转区域 GA 的 `--init mixed` 注入一个图合并解，再补贪心与随机种子。`--init greedy-mixed` 复现此前只用贪心和随机个体的初始化。固定方向版参数不变。

## 固定方向数据流

```text
P3/P6 图像 -> load_ppm -> Sample.puzzle -> A 的 matcher -> CostMatrix
                         Sample.truth -------------------------------> 评分
模拟图 -> make_sample -> fixture_costs（开发专用）-----------> CostMatrix
CostMatrix + SolverConfig -> B 或 C -> Solution -> 统一计分 -> 输出与回放
```

1. [puzzle.h](../include/core/puzzle.h) 定义像素、切块和 Layout。图像从左上角开始，先行后列。第 r 行 c 列存放碎片编号 `layout[r*cols+c]`。碎片 id 从 0 开始，按打乱后顺序编号，id 不表示原位置。truth 的方向也是位置到编号。求解器只收代价矩阵及配置，不能读取 truth 或外部答案。
2. [cost_matrix.h](../include/core/cost_matrix.h) 中 `right(a,b)` 表示 b 在 a 右，`down(a,b)` 表示 b 在 a 下。反向按交换编号查询。只能通过 set_right 和 set_down 写入。先构造 CostMatrix(n)，填完全部非对角项，保持对角为正无穷，再调用 validate()。代价越低越好。若左右按相反方向各自外推，会破坏统一代价的定义。
3. [solver.h](../include/core/solver.h) 中 Solution 保存最终最佳布局、逐代快照和是否超时。每个 Snapshot 保存代号、相对搜索起点的毫秒数、当前种群平均代价、历史最优布局。优先返回已完整评价的合法解。记录最后一代，禁止用真值判断是否提前退出。快照向量在内存中占 O(GN)，大规模运行可改成流式写盘。
4. [calculate_cost](../src/core/cost_matrix.cpp) 只计右边和下面，合计 2N−rows−cols 条。每次求值会检查布局。遗传模块可在初期直接使用，后续若引入增量更新，要以完整重算为基准做随机交换一致性测试。
5. [评价模块](../src/evaluation/metrics.cpp) 按真实位置的反向索引判断有向相邻，跨行不算。单块约定邻接率为 1。两类准确率均为 0 到 1 的比例，其余 exact 和 timed_out 为 0 或 1。

## 各模块可以独立运行

- A 使用 [six.ppm](../data/samples/six.ppm)。RGB 三通道相同，不除以像素数，不开根号。SSD 是相邻颜色差的平方和。预测项按 `(2*v-u-w)^2` 累加，u、v 是边界内最后两个值，w 为下一块首个值。融合为 `(1-lambda)*SSD+lambda*预测项`。纯色差最小值应为 12450，等权融合最小值应为 6825。实现中先转有符号或浮点类型，累加用 double。
- B 使用字典序穷举小图，另提供固定起点的单次贪心、多起点贪心和图合并。单次贪心第一块选乱序编号 0。CLI 将穷举限制在 9 块，直接调用仍应在算法内部检查。A 的代码没有写好时可用模拟表。
- B 的 `--solver graph` 调用 `solve_graph(cost, config)`。先平衡候选权重，再用 2 × 2 方块验证相邻关系，扩展可靠区域并校正偏移。与原始图合并候选按输入代价择优。单行、单列或超过 1024 块只使用原始图合并。
- `Solution.merges` 保存初拼合并步骤，方向 0、1、2、3 分别表示 b 在 a 的右、左、下、上。装箱和平移可能改变邻接，最终排列以 `Solution.layout` 为准。
- C 的 `solve_genetic` 使用 OX，`solve_improved_genetic` 使用区域交叉。后者接受不超过种群规模的合法初始布局，缺额随机补足。只有 `region-ga` 支持 `--init random|mixed` 和 `--local-search 0|1`，默认随机初始化并关闭局部搜索。混合模式由主程序调用 B 的图合并与指定起点贪心，计入搜索预算。详见[算法说明](genetic.md)。
- 入口 [experiment.cpp](../src/experiment.cpp) 集中选择算法。只有 core 是三个算法的共同依赖。添加求解方法时同步更新函数声明、调用入口、帮助、测试及本说明。

## 测试数据

| fixture | 原图有向邻居 | 其他非自身项 |
|---|---:|---:|
| easy | 1 | 100 |
| normal | 1 至 10 | 10 至 100 |
| hard | 1 至 30 | 10 至 100 |
| flat | 1 | 1 |

这些数来自真值，不可用于真实图片实验。hard 的最低代价可能对应错误布局，flat 只检查合法性。矩阵在内存中生成，测试用例见 tests/test_core.cpp。图片默认读 P3/P6 PPM，maxval 255，方块边长至少 2。当前防误分配限制为 4096 块、图像总像素数不超过 16777216，单边不超过 16384。大规模实验前先核算内存。

## 每次实验的目录

| 文件 | 约定 |
|---|---|
| metrics.csv | 一行配置和结果。mode 为 demo、fixture、image 之一，demo 优先。prep_ms 含代价表生成与校验，search_ms 计求解调用，均不含读图、独立评分和写盘。init 和 local_search 区分初始化方式与局部搜索开关。 |
| layout.csv | 每格的行、列、输出编号和真实编号。仅供事后核查与回放。 |
| convergence.csv | 每个快照一行，第 0 代为初始种群。layout 列为空格分隔的完整排列。evaluated 是该代纳入均值的个体数（含精英），超时可能不足一代。没有历史时只有表头。 |
| shuffled.ppm、result.ppm | 打乱图与算法最终输出，使用标准二进制 P6 格式。 |

用 --shuffle-seed 控制输入，--seed 控制算法，--time-limit 单位秒。多于一块时，若打乱后整幅排列碰巧完全未变，会重抽。单个碎片仍可留在原位。跨标准库时随机分布实现可能不同。严谨复现应归档构建环境、输入图、配置、打乱图与独立真值表，不依赖种子跨平台完全一致。启动批处理时在项目根目录执行，配置键与 CLI 去掉前缀 -- 后一致。jobs 中字段会覆盖 common，seeds 展开成多次运行。

第一版的 Python 入口把实际输入保存在每次运行目录的 input.ppm，裁剪范围保存在 input.txt。上述实验文件位于其 output 子目录。回放中的贪心步骤由最终选中布局按行展开，展示该起点的放置顺序。基础版没有遗传代数，convergence.csv 只保留表头。
