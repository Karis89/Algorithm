# 拼图展示选图

在 GitHub 上点击下方图片链接，选择 **Download raw file** 即可保存原图。也可以从仓库首页选择 **Code → Download ZIP**，解压后打开 `data/datasets/repetition/`。

## 五分钟展示建议

下表数据来自固定方向版。若展示每块都可能旋转的版本，使用[旋转实验记录](../docs/rotation.md)中的数字和回放，两个版本的邻接指标定义不同。

| [城市 · 10×10](datasets/repetition/city.jpg) | [砖石墙 · 20×20](datasets/repetition/patterned_brick_wall_02.jpg) |
|---|---|
| ![城市](datasets/repetition/city.jpg) | ![砖石墙](datasets/repetition/patterned_brick_wall_02.jpg) |
| **成功案例**　随机初始化的区域遗传算法在第 2 代放对 78 块，第 3 代放对全部 100 块。 | **错位案例**　400 块都偏离原位，但 760 条接缝中有 583 条正确，邻接准确率为 76.71%。其中 300 块统一向左偏一列、向下偏一行。 |

城市图取中心 680×680 像素，随机种子 11，关闭变异与局部搜索。砖石墙取中心 1020×1020 像素，随机种子 42，使用混合初始化、5% 变异率和定向局部搜索。两次均采用融合匹配，权重 0.5，打乱种子 17，种群 40，最多 50 代。以上为两次单独的演示记录，不能直接用来比较算法优劣。

## 全部样本与来源

| 类别 | 原图 | 来源 |
|---|---|---|
| 城市建筑 | [city.jpg](datasets/repetition/city.jpg) | 视觉中国，组内提供 |
| 山地风景 | [scenery.jpg](datasets/repetition/scenery.jpg) | 视觉中国，组内提供 |
| 天空插画 | [illustration.jpg](datasets/repetition/illustration.jpg) | 组内提供 |
| 砖石墙 | [patterned_brick_wall_02.jpg](datasets/repetition/patterned_brick_wall_02.jpg) | [Poly Haven](https://polyhaven.com/a/patterned_brick_wall_02) · CC0 |
| 公寓窗格 | [windows.jpg](datasets/repetition/windows.jpg) | [Rene Bieder](https://commons.wikimedia.org/wiki/File:Brown_apartment_building_%28Unsplash%29.jpg) · CC0 |
| 图书馆书架 | [bookshelves.jpg](datasets/repetition/bookshelves.jpg) | [Davide Cantelli](https://commons.wikimedia.org/wiki/File:Library_Books_Bookshelves_%28Unsplash%29.jpg) · CC0 |
| 向日葵田 | [sunflowers.jpg](datasets/repetition/sunflowers.jpg) | [Ivan Cabañas](https://commons.wikimedia.org/wiki/File:Field_of_sunflowers_%28Unsplash%29.jpg) · CC0 |
| 红砖墙 | [brick_wall_001.jpg](datasets/repetition/brick_wall_001.jpg) | [Poly Haven](https://polyhaven.com/a/brick_wall_001) · CC0 |
| 陶瓦 | [clay_roof_tiles.jpg](datasets/repetition/clay_roof_tiles.jpg) | [Poly Haven](https://polyhaven.com/a/clay_roof_tiles) · CC0 |
| 人字形铺砖 | [herringbone_brick.jpg](datasets/repetition/herringbone_brick.jpg) | [Poly Haven](https://polyhaven.com/a/herringbone_brick) · CC0 |
| 金属卷帘门 | [painted_metal_shutter.jpg](datasets/repetition/painted_metal_shutter.jpg) | [Poly Haven](https://polyhaven.com/a/painted_metal_shutter) · CC0 |
| 矩形外墙砖 | [rectangular_facade_tiles.jpg](datasets/repetition/rectangular_facade_tiles.jpg) | [Poly Haven](https://polyhaven.com/a/rectangular_facade_tiles) · CC0 |

前 3 张图片的权利归原权利人所有，请按各自许可使用。其余 9 张的同名 JSON 文件记录了作者、来源、许可和 SHA-256。仓库另附[六块算例](samples/six.ppm)，用于验证匹配公式。

这 12 张图片已用于开发和演示筛选。同一张图的不同裁剪版本应留在同一数据集。Git 默认忽略 `data/datasets/` 中新增的未跟踪文件，已纳入版本管理的图片会随仓库一起下载。
