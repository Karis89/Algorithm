# 来源与实现边界

项目骨架由 OpenAI Codex 根据小组讨论方案生成，包含构建配置、数据准备、模拟代价、公共计分、测试框架和实验脚本。六块样例来自本项目详细设计方案中的合成线性渐变。2026-12-20 的第一版由 Codex 根据小组介绍、接口约定和已有测试辅助实现。新增内容包括接缝匹配、递归穷举、两种逐格贪心、脚本、回放和测试。遗传算法仍为占位。请按课程要求复核并说明工具使用范围。

## 拟参考论文

1. Sholomon, D., David, O., Netanyahu, N. S. [A Genetic Algorithm-Based Solver for Very Large Jigsaw Puzzles](https://openaccess.thecvf.com/content_cvpr_2013/papers/Sholomon_A_Genetic_Algorithm-Based_2013_CVPR_paper.pdf). CVPR 2013. DOI 10.1109/CVPR.2013.231。式 1–2 为匹配及总分，算法 1–2 说明遗传搜索与分阶段交叉，图 3 讨论错位。我们的 RGB 代价和拟议的小种群锦标赛设置有别于原文，不能据此声称完整复现。
2. Pomeranz, D., Shemesh, M., Ben-Shahar, O. A Fully Automated Greedy Square Jigsaw Puzzle Solver. CVPR 2011, pp. 9–16。用于理解双向最佳邻居。逐格填充是本项目的简化基线。

## 代码与依赖

第一版的接缝公式取自本项目介绍和 docs/interfaces.md，搜索按 src/baseline 的原任务提示实现。未引入论文源码。C++ 标准容器承担存储，随机数引擎和分布用于打乱及测试数据生成，计时用 steady_clock。图像基础读写使用自带的 PPM 例程。Pillow 用于格式转换、可选裁边和将乱序图导出为独立 PNG。没有链接外部图像匹配、优化或遗传算法库。

后续参考他人实现时，在相关文件旁注明原作者、链接、版本、对应函数、许可证和改动，并同步填表。只引用论文思路时注明论文节号，避免把参考算法描述成原创。

| 文件和函数 | 作者及链接 | 版本或章节 | 借鉴内容、修改和许可 |
|---|---|---|---|
| 待补充 | | | |
