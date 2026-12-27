# 来源与实现边界

当前项目骨架由 OpenAI Codex 根据小组讨论方案生成，包含构建配置、数据准备、模拟代价、公共计分、测试框架和实验脚本。六块样例来自本项目详细设计方案中的合成线性渐变。第一版的匹配、切块、脚本和回放由 Codex 辅助实现。整合版本沿用 B 组的穷举、贪心和图合并。C 的搜索代码、联调、测试与说明由 Codex 按讨论方案编写。使用者应复核共用代码，按课程对来源和辅助工具的要求说明使用范围。

## 拟参考论文

1. Sholomon, D., David, O., Netanyahu, N. S. [A Genetic Algorithm-Based Solver for Very Large Jigsaw Puzzles](https://openaccess.thecvf.com/content_cvpr_2013/papers/Sholomon_A_Genetic_Algorithm-Based_2013_CVPR_paper.pdf). CVPR 2013. DOI 10.1109/CVPR.2013.231。式 1–2 为匹配及总分，算法 1–2 说明遗传搜索与分阶段交叉，图 3 讨论错位。我们的 RGB 代价和拟议的小种群锦标赛设置有别于原文，不能据此声称完整复现。
2. Pomeranz, D., Shemesh, M., Ben-Shahar, O. A Fully Automated Greedy Square Jigsaw Puzzle Solver. CVPR 2011, pp. 9–16。用于理解双向最佳邻居。逐格填充是本项目的简化基线。

## 代码与依赖

旋转图合并延续本项目 B 组 [baseline.cpp](../src/baseline/baseline.cpp) 与 [context.cpp](../src/baseline/context.cpp) 中的区域装箱、2×2 验证、生长与偏移校正思路。旋转版由 Codex 辅助改写，使用物理边和局部旋转坐标、双向前 8 名稀疏候选，并以原接缝代价选择输出。详见[算法与实测](rotation.md)。

[旋转扩展](rotation.md)由 Codex 按小组讨论方案辅助实现。区域交叉沿用文献 [1] 的分阶段思路，在本项目中改为比较随碎片一起旋转的物理边。旋转版的双向外推、接缝评分和朝向联合交换均在 `src/rotation/` 实现，未引入额外求解库。

C 的区域交叉按设计书中对文献 [1] 算法 2 的概述实现，混合种群与定向交换见[实现说明](genetic.md)。C++ 标准容器承担存储，随机数引擎和分布用于测试数据生成与搜索，计时用 steady_clock。图像基础读写目前是自带的 PPM 例程。Pillow 用于格式转换、可选裁边和独立碎片导出。没有链接外部图像匹配、优化或遗传算法库。

后续参考他人实现时，在相关文件旁注明原作者、链接、版本、对应函数、许可证和改动，并同步填表。只引用论文思路时注明论文节号，避免把参考算法描述成原创。

| 文件和函数 | 作者及链接 | 版本或章节 | 借鉴内容、修改和许可 |
|---|---|---|---|
| 待补充 | | | |
