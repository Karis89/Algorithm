# 三人如何协作

## 第一次对齐

1. 一人把解压后的 JigsawSolver 目录作为仓库根目录，确认没有包含 build、results、个人信息或无权分享的图片。不要把上层整个工作区推到远程。
2. 在 GitHub 新建空的私有仓库，邀请另外两名成员。下面是仓库负责人的初始化示例。已有仓库直接使用现有配置，无需重复初始化。
   
   ```powershell
   git init -b main
   git add .
   git status --short
   git commit -m "建立三人共用的拼图实验骨架"
   git remote add origin <替换为私有仓库地址>
   git push -u origin main
   ```

3. 其他两人各自 clone 同一个仓库，先按 README 运行测试。共同确定矩阵方向、布局编号规则和第一版实验范围。约定公共接口变动先在群里说明，避免两人同时改同一个头文件。

## 每次做一个小任务

以 A 为例，B、C 替换分支名和测试名。合并后从最新 main 新建下一个分支。

```powershell
git switch main
git pull --ff-only
git switch -c feature/matching-ssd
# 在 matcher.cpp 和 test_matching.cpp 中工作
cmake --build --preset dev --target test_matching
ctest --preset dev -R "^matching$" -V
git add src/matching tests/test_matching.cpp
git diff --cached
git commit -m "实现向右和向下的 SSD，核对六块算例"
git push -u origin feature/matching-ssd
```

在 GitHub 发起 Pull Request，写明动机、接口变化、实际验证命令、仍跳过的项目、所参考的文献或代码。请一位同伴复核。合并前全量编译和测试一次。不要在尚有改动时直接切换到他人分支，也不要用强制推送覆盖同学的提交。

## 开发顺序

| 阶段 | A | B | C |
|---|---|---|---|
| 独立启动 | 读取六块样例，完成 SSD | easy 矩阵的穷举最优解 | 生成种群，检查排列、选择和普通交叉 |
| 首次集成 | 预测误差与融合 | 单起点和多起点贪心 | 三阶段交叉及种群历史 |
| 正式对比 | E1 匹配权重 | E2 求解和独立评分 | E3 改进消融 |
| 共同验收 | E4 规模测试、失败案例复盘、整理报告和 PPT、互相复现 | | |

各人可先用测试程序工作。有人尚未实现时不要让其他模块去包含其 .cpp，也不要在算法内部重新读图、读答案或写全局 CSV。公共评分器已提供，B 可重点补充边界测试、基准求解和实验复核。功能完成后把新增测试和文档一起合并。
