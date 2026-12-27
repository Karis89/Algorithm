# 旋转拼图演示素材

在 GitHub 切换到 `feature/rotation`，点击 **Code → Download ZIP** 并解压。将同一目录内的 HTML 与 `shuffled.png` 放在一起，双击 HTML 即可离线回放。做 PPT 时可直接插入 PNG 和 SVG。图片来源和使用范围见[样本说明](../data/datasets.md)。

## 五分钟展示选图

| 城市，旋转种子 29 | 打乱输入 | B 评分对齐图 | B+C 评分对齐图 |
|---|---|---|---|
| 10×10 | ![城市打乱](city-29/shuffled.png) | ![城市图合并](city-29/b-aligned.png) | ![城市联合求解](city-29/bc-aligned.png) |
| 砖石墙，旋转种子 29 | ![砖石墙打乱](wall-29/shuffled.png) | ![砖石墙图合并](wall-29/b-aligned.png) | ![砖石墙联合求解](wall-29/bc-aligned.png) |

**先看城市图。** [B 回放](city-29/b-replay.html)点“从头看”，观察基础合并过程中最大区域从 2 块长到 85 块。B 最终已拼对全部 100 块。[B+C 回放](city-29/bc-replay.html)中第 0 代已经完整还原。切换“最终输出”和“评分对齐”说明整体朝向为何不唯一。此前“第 2 代还原”的例子采用随机初始化，属于[另一组实验](../docs/rotation.md)。

**再看砖石墙。** [B 回放](wall-29/b-replay.html)与 [B+C 回放](wall-29/bc-replay.html)使用相同输入。正确接缝从 542 条增加到 604 条，但位置与朝向同时正确的碎片从 3 块变成了 0 块。切换“对照原图”并观察砖缝位置。换成[旋转种子 32](wall-32/bc-replay.html)，联合求解可以拼对 319 块。两次都要注明种子，不能把单次效果当作平均结果。

| 目录 | 对应实验编号 B / B+C | 正确接缝 B → B+C | 位置与朝向均正确 B → B+C | 收敛曲线 |
|---|---|---|---|---|
| [城市 29](city-29/) | 0001 / 0002 | 180 → 180 | 100 → 100 | [SVG](city-29/bc-convergence.svg) |
| [砖石墙 29](wall-29/) | 0011 / 0012 | 542 → 604 | 3 → 0 | [SVG](wall-29/bc-convergence.svg) |
| [砖石墙 32](wall-32/) | 0017 / 0018 | 542 → 593 | 3 → 319 | [SVG](wall-32/bc-convergence.svg) |

每个目录中，`reference.png` 是实际裁剪后的参考图，`shuffled.png` 是两个方法共用的输入。`b-` 和 `bc-` 分别代表 B 和 B+C。`result.png` 后缀表示原始输出，`aligned.png` 后缀表示将整个输出旋转至评分方向，没有单独调整碎片。曲线中的 Best 和 Mean 是接缝总代价，越低越好。

[五个种子的对比图](../report/data/wall-comparison.svg) · [成对数据](../report/data/pairs.csv) · [报告实验说明](../report/data/README.md)
